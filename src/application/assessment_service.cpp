#include "hsa/assessment.hpp"
#include "hsa/version.hpp"

#include <cmath>

namespace hsa {
namespace {

std::string compilerDescription() {
#if defined(__clang__)
    return std::string("Clang ") + __clang_version__;
#elif defined(__GNUC__)
    return std::string("GCC ") + __VERSION__;
#elif defined(_MSC_VER)
    return "MSVC " + std::to_string(_MSC_VER);
#else
    return "unknown compiler";
#endif
}

std::string buildTypeDescription() {
#if defined(NDEBUG)
    return "Release";
#else
    return "Debug";
#endif
}

} // namespace

const MethodAssessment* AssessmentResult::method(const std::string& id) const {
    for (const auto& item : methods) {
        if (item.method == id) return &item;
    }
    return nullptr;
}

const MethodAssessment* AssessmentResult::primary() const {
    return method(primary_method);
}

MethodComparison AssessmentResult::comparison() const {
    MethodComparison comparison;
    const MethodAssessment* linear = method("linear_iiw");
    const MethodAssessment* quadratic = method("quadratic_iiw");
    if (linear == nullptr || quadratic == nullptr) return comparison;

    comparison.available = true;
    comparison.linear_hot_spot_range_mpa = linear->pipeline.hot_spot_range_corrected_mpa;
    comparison.quadratic_hot_spot_range_mpa = quadratic->pipeline.hot_spot_range_corrected_mpa;
    comparison.sigma_difference_mpa = comparison.quadratic_hot_spot_range_mpa -
                                      comparison.linear_hot_spot_range_mpa;
    if (comparison.linear_hot_spot_range_mpa != 0.0) {
        comparison.sigma_relative_difference_percent =
            100.0 * comparison.sigma_difference_mpa / comparison.linear_hot_spot_range_mpa;
    }
    comparison.linear_damage = linear->pipeline.damage.total_damage;
    comparison.quadratic_damage = quadratic->pipeline.damage.total_damage;
    comparison.damage_difference = comparison.quadratic_damage - comparison.linear_damage;
    if (comparison.linear_damage != 0.0) {
        comparison.damage_relative_difference_percent =
            100.0 * comparison.damage_difference / comparison.linear_damage;
    }
    return comparison;
}

Result<AssessmentResult> AssessmentService::run(const AssessmentConfiguration& configuration,
                                                const StressDataset& dataset) const {
    return run(configuration, dataset, {}, {}, {}, {});
}

Result<AssessmentResult> AssessmentService::run(const AssessmentConfiguration& configuration,
                                                const StressDataset& dataset,
                                                const std::string& datasetPath,
                                                const std::string& configurationPath,
                                                const std::string& configSha256,
                                                const std::string& datasetSha256) const {
    std::vector<std::string> columns;
    columns.reserve(dataset.columns().size());
    for (const auto& column : dataset.columns()) columns.push_back(column.name);

    auto valid = validateConfiguration(configuration, columns);
    if (!valid) return valid.error();

    auto convention = parseFatigueConvention(toString(configuration.sn.convention));
    if (!convention) return convention.error();
    auto curveParameters = SNParameters::create(
        configuration.sn.fatigue_class_mpa, configuration.sn.m1, configuration.sn.m2,
        configuration.sn.n_knee, configuration.sn.n_cut, convention.value(), configuration.sn.n_c);
    if (!curveParameters) return curveParameters.error();
    SNCurve curve(curveParameters.value());

    ThicknessCorrection thickness(configuration.thickness_correction.t_ref_mm,
                                  configuration.thickness_correction.n_t);
    auto thicknessValid = thickness.validate(configuration.geometry.plate_thickness_mm);
    if (!thicknessValid) return thicknessValid.error();

    auto rainflowResult =
        parseRainflowConvention(configuration.extrapolation.rainflow_convention);
    if (!rainflowResult) return rainflowResult.error();
    const RainflowConvention rainflow = rainflowResult.value();
    const bool reversals =
        configuration.stress_history.representation == HotSpotRepresentation::Reversals;

    AssessmentResult result;
    result.assessment_id = configuration.assessment_id.empty()
                               ? suggestedAssessmentId(configuration.project_name)
                               : configuration.assessment_id;
    result.configuration = configuration;
    result.dataset_path = datasetPath;
    result.configuration_path = configurationPath;
    result.configuration_sha256 = configSha256;
    result.dataset_sha256 = datasetSha256;
    result.sample_count = dataset.sampleCount();
    result.software_version = kApplicationVersion;
    result.compiler = compilerDescription();
    result.build_type = buildTypeDescription();

    auto runMethod = [&](const std::string& id,
                         const std::vector<double>& ratios) -> Result<MethodAssessment> {
        auto strategy = makeExtrapolationStrategy(id);
        if (!strategy) return strategy.error();
        auto pipeline = runPipeline(dataset, *strategy.value(), ratios, curve, thickness,
                                    configuration.geometry.plate_thickness_mm, rainflow, reversals);
        if (!pipeline) return pipeline.error();
        MethodAssessment assessment;
        assessment.method = strategy.value()->id();
        assessment.pipeline = std::move(pipeline.value());
        return ok(std::move(assessment));
    };

    if (configuration.includesLinear()) {
        auto linear = runMethod("linear_iiw", {0.4, 1.0});
        if (!linear) return linear.error();
        result.methods.push_back(std::move(linear.value()));
    }
    if (configuration.includesQuadratic()) {
        auto quadratic = runMethod("quadratic_iiw", {0.4, 0.9, 1.4});
        if (!quadratic) return quadratic.error();
        result.methods.push_back(std::move(quadratic.value()));
    }
    if (result.methods.empty()) {
        return fail<AssessmentResult>(ErrorCode::ConfigurationError,
                                      "No assessment method was selected");
    }
    result.primary_method = result.methods.front().method;

    if (configuration.robustness.enabled) {
        RobustnessOptions options;
        options.samples_per_axis = configuration.robustness.samples_per_axis;
        options.include_corners = true;

        for (const auto& method : result.methods) {
            auto strategy = makeExtrapolationStrategy(method.method);
            if (!strategy) return strategy.error();
            std::vector<DistanceInterval> intervals;
            for (double ratio : strategy.value()->nominalRatios()) {
                const DistanceInterval* interval = configuration.intervalFor(ratio);
                if (interval == nullptr) {
                    return fail<AssessmentResult>(
                        ErrorCode::ConfigurationError,
                        "Robustness interval missing for a required reference distance",
                        std::to_string(ratio));
                }
                intervals.push_back(*interval);
            }
            auto study = RobustnessStudy::run(dataset, *strategy.value(), intervals, curve,
                                              thickness, configuration.geometry.plate_thickness_mm,
                                              rainflow, options, reversals);
            if (!study) return study.error();
            result.robustness.push_back(std::move(study.value()));
        }
    }

    if (configuration.sn.convention == FatigueConvention::ConstantAmplitude) {
        result.warnings.push_back(
            "CA convention: ranges below the constant-amplitude fatigue limit contribute zero "
            "damage. This is an engineering convention, not a physical threshold.");
    } else {
        result.warnings.push_back(
            "VA convention: the secondary S-N branch is used between the cut-off and knee "
            "stress ranges. Damage below the cut-off is not accumulated.");
    }
    result.warnings.push_back(
        "Miner damage D >= 1 is a codified design index, not a universal physical failure "
        "threshold.");
    if (!result.configuration.robustness.enabled) {
        result.warnings.push_back("Robustness study is disabled for this assessment.");
    }

    return ok(std::move(result));
}

} // namespace hsa
