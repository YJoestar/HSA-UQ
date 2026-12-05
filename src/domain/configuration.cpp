#include "hsa/configuration.hpp"
#include "hsa/extrapolation.hpp"
#include "hsa/rainflow.hpp"
#include "hsa/version.hpp"

#include <algorithm>
#include <cmath>
#include <cctype>

namespace hsa {

std::string toString(DataOrigin origin) {
    switch (origin) {
    case DataOrigin::Analytical: return "analytical";
    case DataOrigin::Synthetic: return "synthetic";
    case DataOrigin::CalculixFea: return "calculix_fea";
    case DataOrigin::IndependentBenchmark: return "independent_benchmark";
    case DataOrigin::Experimental: return "experimental";
    }
    return "synthetic";
}

Result<DataOrigin> parseDataOrigin(const std::string& value) {
    if (value == "analytical") return ok(DataOrigin::Analytical);
    if (value == "synthetic") return ok(DataOrigin::Synthetic);
    if (value == "calculix_fea" || value == "fea_calculix") return ok(DataOrigin::CalculixFea);
    if (value == "independent_benchmark") return ok(DataOrigin::IndependentBenchmark);
    if (value == "experimental") return ok(DataOrigin::Experimental);
    return fail<DataOrigin>(ErrorCode::SchemaError, "Unsupported data origin", value);
}

std::string toString(HotSpotRepresentation representation) {
    return representation == HotSpotRepresentation::Sampled ? "sampled" : "reversals";
}

Result<HotSpotRepresentation> parseRepresentation(const std::string& value) {
    if (value == "sampled") return ok(HotSpotRepresentation::Sampled);
    if (value == "reversals") return ok(HotSpotRepresentation::Reversals);
    return fail<HotSpotRepresentation>(ErrorCode::SchemaError,
                                       "Unsupported stress-history representation", value);
}

const std::string* StressHistorySpec::columnForRatio(double ratio) const {
    for (const auto& mapping : columns) {
        if (std::abs(mapping.ratio_to_thickness - ratio) <= 1e-12) return &mapping.column_name;
    }
    return nullptr;
}

bool AssessmentConfiguration::includesLinear() const {
    return extrapolation.method == "linear_iiw" || extrapolation.method == "linear" ||
           isComparison();
}

bool AssessmentConfiguration::includesQuadratic() const {
    return extrapolation.method == "quadratic_iiw" || extrapolation.method == "quadratic" ||
           isComparison();
}

bool AssessmentConfiguration::isComparison() const {
    return extrapolation.method == "comparison" || extrapolation.method == "both";
}

std::vector<double> AssessmentConfiguration::requiredRatios() const {
    if (isComparison()) return {0.4, 0.9, 1.0, 1.4};
    if (includesQuadratic()) return {0.4, 0.9, 1.4};
    return {0.4, 1.0};
}

const DistanceInterval* AssessmentConfiguration::intervalFor(double ratio) const {
    for (const auto& interval : robustness.intervals) {
        if (std::abs(interval.nominal - ratio) <= 1e-12) return &interval;
    }
    return nullptr;
}

namespace {

Result<void> requireText(const std::string& value, const std::string& field) {
    if (value.empty()) {
        return fail<void>(ErrorCode::SchemaError, "Missing mandatory field", field);
    }
    return success();
}

Result<void> checkFinitePositive(double value, const std::string& field) {
    if (!std::isfinite(value) || value <= 0.0) {
        return fail<void>(ErrorCode::ConfigurationError, "Value must be finite and positive", field);
    }
    return success();
}

bool close(double a, double b) {
    return std::abs(a - b) <= 1e-12 * std::max({1.0, std::abs(a), std::abs(b)});
}

Result<void> validateDistanceList(const std::vector<double>& distances,
                                  const std::vector<double>& expected,
                                  const std::string& field) {
    if (distances.size() != expected.size()) {
        return fail<void>(ErrorCode::ConfigurationError,
                          "Reference-distance list does not match the selected IIW method", field);
    }
    for (std::size_t i = 0; i < expected.size(); ++i) {
        if (!std::isfinite(distances[i]) || !close(distances[i], expected[i])) {
            return fail<void>(ErrorCode::ConfigurationError,
                              "The nominal IIW reference distances are fixed by the selected "
                              "method; use the robustness intervals to perturb them",
                              field);
        }
    }
    return success();
}

} // namespace

Result<void> validateConfiguration(const AssessmentConfiguration& config,
                                   const std::vector<std::string>& availableColumns) {
    if (config.schema_version != kSchemaVersion) {
        return fail<void>(ErrorCode::SchemaError, "Unsupported schema version",
                          config.schema_version);
    }
    auto origin = parseDataOrigin(config.provenance.data_origin);
    if (!origin) return origin.error();

    auto text = requireText(config.provenance.solver, "provenance.solver");
    if (!text) return text.error();
    text = requireText(config.provenance.solver_version, "provenance.solver_version");
    if (!text) return text.error();
    text = requireText(config.provenance.stress_recovery, "provenance.stress_recovery");
    if (!text) return text.error();
    text = requireText(config.provenance.git_sha, "provenance.git_sha");
    if (!text) return text.error();

    if (config.geometry.hot_spot_type != "a") {
        return fail<void>(ErrorCode::UnsupportedJointError,
                          "Only IIW type 'a' hot spots are supported",
                          config.geometry.hot_spot_type);
    }
    if (config.geometry.joint_family != "welded_plate") {
        return fail<void>(ErrorCode::UnsupportedJointError,
                          "Only the welded plate joint family is supported",
                          config.geometry.joint_family);
    }
    auto positive = checkFinitePositive(config.geometry.plate_thickness_mm,
                                        "geometry.plate_thickness_mm");
    if (!positive) return positive.error();
    if (!std::isfinite(config.material.youngs_modulus_gpa) ||
        config.material.youngs_modulus_gpa <= 0.0) {
        return fail<void>(ErrorCode::ConfigurationError, "Young's modulus must be positive");
    }
    if (!std::isfinite(config.material.poisson_ratio) || config.material.poisson_ratio <= -1.0 ||
        config.material.poisson_ratio >= 0.5) {
        return fail<void>(ErrorCode::ConfigurationError,
                          "Poisson's ratio must lie strictly between -1 and 0.5");
    }

    text = requireText(config.stress_history.file, "stress_history.file");
    if (!text) return text.error();
    text = requireText(config.stress_history.time_column, "stress_history.time_column");
    if (!text) return text.error();
    if (config.stress_history.time_unit != "s") {
        return fail<void>(ErrorCode::ConfigurationError,
                          "Only seconds ('s') are supported for the time column",
                          config.stress_history.time_unit);
    }
    if (config.stress_history.stress_unit != "MPa" &&
        config.stress_history.stress_unit != "mpa") {
        return fail<void>(ErrorCode::ConfigurationError,
                          "Only MPa are supported for stress columns",
                          config.stress_history.stress_unit);
    }
    if (config.stress_history.columns.empty()) {
        return fail<void>(ErrorCode::SchemaError, "No stress-column mapping was supplied");
    }
    for (std::size_t i = 0; i < config.stress_history.columns.size(); ++i) {
        const auto& mapping = config.stress_history.columns[i];
        auto ratio = checkFinitePositive(mapping.ratio_to_thickness,
                                         "stress_history.columns ratio");
        if (!ratio) return ratio.error();
        text = requireText(mapping.column_name, "stress_history.columns column");
        if (!text) return text.error();
        for (std::size_t j = i + 1; j < config.stress_history.columns.size(); ++j) {
            if (close(mapping.ratio_to_thickness,
                      config.stress_history.columns[j].ratio_to_thickness)) {
                return fail<void>(ErrorCode::ConfigurationError,
                                  "Duplicate stress-column reference ratio");
            }
        }
    }
    for (double required : config.requiredRatios()) {
        const std::string* column = config.stress_history.columnForRatio(required);
        if (!column) {
            return fail<void>(ErrorCode::SchemaError,
                              "Required reference location is not mapped",
                              "x/t = " + std::to_string(required));
        }
        if (std::find(availableColumns.begin(), availableColumns.end(), *column) ==
            availableColumns.end()) {
            return fail<void>(ErrorCode::InputDataError,
                              "Mapped stress column is missing from the CSV header", *column);
        }
    }

    if (!isKnownExtrapolationMethod(config.extrapolation.method) && !config.isComparison()) {
        return fail<void>(ErrorCode::ConfigurationError, "Unsupported extrapolation method",
                          config.extrapolation.method);
    }
    if (config.extrapolation.reference_distances_ratio.empty()) {
        return fail<void>(ErrorCode::SchemaError,
                          "extrapolation.reference_distances_ratio is mandatory");
    }
    if (config.isComparison()) {
        std::vector<double> all{0.4, 0.9, 1.0, 1.4};
        auto dist = validateDistanceList(config.extrapolation.reference_distances_ratio, all,
                                         "extrapolation.reference_distances_ratio");
        if (!dist) return dist.error();
    } else {
        auto strategy = makeExtrapolationStrategy(config.extrapolation.method);
        if (!strategy) return strategy.error();
        auto dist = validateDistanceList(config.extrapolation.reference_distances_ratio,
                                         strategy.value()->nominalRatios(),
                                         "extrapolation.reference_distances_ratio");
        if (!dist) return dist.error();
    }

    auto rainflowConvention = parseRainflowConvention(config.extrapolation.rainflow_convention);
    if (!rainflowConvention) return rainflowConvention.error();

    auto snValid = config.sn.validate();
    if (!snValid) return snValid.error();

    auto tref = checkFinitePositive(config.thickness_correction.t_ref_mm,
                                    "thickness_correction.t_ref_mm");
    if (!tref) return tref.error();
    if (!std::isfinite(config.thickness_correction.n_t) ||
        config.thickness_correction.n_t < 0.0) {
        return fail<void>(ErrorCode::ConfigurationError,
                          "Thickness exponent must be finite and non-negative");
    }

    if (config.robustness.samples_per_axis < 1 || config.robustness.samples_per_axis > 21) {
        return fail<void>(ErrorCode::ConfigurationError,
                          "robustness.samples_per_axis must lie between 1 and 21");
    }
    std::vector<double> needed = config.requiredRatios();
    if (config.isComparison()) {
        needed = {0.4, 0.9, 1.0, 1.4};
    }
    for (const auto& interval : config.robustness.intervals) {
        if (!std::isfinite(interval.nominal) || !std::isfinite(interval.lower) ||
            !std::isfinite(interval.upper)) {
            return fail<void>(ErrorCode::ConfigurationError,
                              "Robustness interval contains a non-finite value");
        }
        if (!(interval.lower > 0.0) || interval.upper < interval.lower) {
            return fail<void>(ErrorCode::ConfigurationError,
                              "Robustness interval bounds are invalid");
        }
        if (interval.nominal < interval.lower || interval.nominal > interval.upper) {
            return fail<void>(ErrorCode::ConfigurationError,
                              "Robustness nominal distance lies outside its bounds");
        }
    }
    if (config.robustness.enabled) {
        for (double ratio : needed) {
            const DistanceInterval* interval = config.intervalFor(ratio);
            if (!interval) {
                return fail<void>(ErrorCode::ConfigurationError,
                                  "Robustness study is enabled but an interval is missing",
                                  "x/t = " + std::to_string(ratio));
            }
            if (!close(interval->nominal, ratio)) {
                return fail<void>(ErrorCode::ConfigurationError,
                                  "Robustness nominal value does not match the IIW reference "
                                  "distance");
            }
        }
    }

    return success();
}

std::string suggestedAssessmentId(const std::string& projectName) {
    std::string cleaned;
    for (char c : projectName) {
        if (std::isalnum(static_cast<unsigned char>(c))) {
            cleaned.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(c))));
        } else if (!cleaned.empty() && cleaned.back() != '-') {
            cleaned.push_back('-');
        }
    }
    while (!cleaned.empty() && cleaned.back() == '-') cleaned.pop_back();
    if (cleaned.empty()) cleaned = "assessment";
    return cleaned;
}

} // namespace hsa
