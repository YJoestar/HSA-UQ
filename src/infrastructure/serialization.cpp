#include "hsa/serialization.hpp"

#include <fstream>
#include <iomanip>
#include <sstream>

namespace hsa {
namespace {

using ordered_json = nlohmann::ordered_json;

ordered_json weightsToJson(const ExtrapolationWeights& weights) {
    ordered_json out = ordered_json::object();
    out["method"] = weights.method;
    out["nominal_configuration"] = weights.nominal_configuration;
    out["ratios"] = weights.ratios;
    out["weights"] = weights.weights;
    out["exact_rational"] = weights.exact_rational;
    out["normative_display"] = weights.normative_display;
    out["sum"] = weights.sum();
    return out;
}

ordered_json snToJson(const SNParameters& parameters) {
    ordered_json out = ordered_json::object();
    out["fatigue_class_mpa"] = parameters.fatigue_class_mpa;
    out["m1"] = parameters.m1;
    out["m2"] = parameters.m2;
    out["N_C"] = parameters.n_c;
    out["N_knee"] = parameters.n_knee;
    out["N_cut"] = parameters.n_cut;
    out["convention"] = toString(parameters.convention);
    return out;
}

ordered_json histogramToJson(const CycleHistogram& histogram) {
    ordered_json out = ordered_json::object();
    out["convention"] = toString(histogram.convention);
    out["reversal_count"] = histogram.reversal_count;
    out["full_cycle_count"] = histogram.full_cycle_count;
    out["half_cycle_count"] = histogram.half_cycle_count;
    out["total_cycles"] = histogram.total_cycles;
    out["residual_range_mpa"] = histogram.residual_range_mpa;
    ordered_json bins = ordered_json::array();
    for (const auto& bin : histogram.bins) {
        ordered_json item = ordered_json::object();
        item["range_mpa"] = bin.range_mpa;
        item["mean_mpa"] = bin.mean_mpa;
        item["cycles"] = bin.cycles;
        item["full_cycles"] = bin.full_cycles;
        item["half_cycles"] = bin.half_cycles;
        bins.push_back(std::move(item));
    }
    out["bins"] = std::move(bins);
    return out;
}

ordered_json damageToJson(const DamageResult& damage) {
    ordered_json out = ordered_json::object();
    out["total_damage"] = damage.total_damage;
    out["total_cycles"] = damage.total_cycles;
    out["cycles_below_cutoff"] = damage.cycles_below_cutoff;
    out["critical"] = damage.critical;
    out["convention"] = toString(damage.convention);
    ordered_json bins = ordered_json::array();
    for (const auto& item : damage.per_bin) {
        ordered_json bin = ordered_json::object();
        bin["range_mpa"] = item.range_mpa;
        bin["mean_mpa"] = item.mean_mpa;
        bin["cycles"] = item.cycles;
        bin["fatigue_life"] = item.fatigue_life;
        bin["contribution"] = item.contribution;
        bin["branch"] = item.branch;
        bin["contributes"] = item.contributes;
        bins.push_back(std::move(bin));
    }
    out["per_bin"] = std::move(bins);
    return out;
}

ordered_json robustnessToJson(const RobustnessResult& robustness) {
    ordered_json out = ordered_json::object();
    out["enabled"] = robustness.enabled;
    ordered_json intervals = ordered_json::array();
    for (const auto& interval : robustness.intervals) {
        intervals.push_back(ordered_json{{"nominal", interval.nominal},
                                         {"lower", interval.lower},
                                         {"upper", interval.upper},
                                         {"enabled", interval.enabled}});
    }
    out["intervals"] = std::move(intervals);
    out["sampled_damage_min"] = robustness.sampled_damage_min;
    out["sampled_damage_max"] = robustness.sampled_damage_max;
    out["corner_damage_min"] = robustness.corner_damage_min;
    out["corner_damage_max"] = robustness.corner_damage_max;
    out["sampled_stress_range_min_mpa"] = robustness.sampled_stress_range_min;
    out["sampled_stress_range_max_mpa"] = robustness.sampled_stress_range_max;
    out["corner_stress_min_mpa"] = robustness.corner_stress_min;
    out["corner_stress_max_mpa"] = robustness.corner_stress_max;
    out["stress_containment_ok"] = robustness.stress_containment_ok;
    out["damage_containment_ok"] = robustness.damage_containment_ok;
    out["nominal_inside_sampled_damage"] = robustness.nominal_inside_sampled_damage;
    out["max_stress_containment_violation_mpa"] =
        robustness.max_stress_containment_violation_mpa;
    out["warnings"] = robustness.warnings;
    ordered_json samples = ordered_json::array();
    for (const auto& sample : robustness.samples) {
        ordered_json item = ordered_json::object();
        item["reference_ratios"] = sample.reference_ratios;
        item["nominal"] = sample.nominal;
        item["corner"] = sample.corner;
        item["max_hot_spot_mpa"] = sample.max_hot_spot_mpa;
        item["min_hot_spot_mpa"] = sample.min_hot_spot_mpa;
        item["hot_spot_range_mpa"] = sample.hot_spot_range_mpa;
        item["damage"] = sample.damage;
        item["total_cycles"] = sample.total_cycles;
        samples.push_back(std::move(item));
    }
    out["samples"] = std::move(samples);
    return out;
}

} // namespace

nlohmann::ordered_json configurationToJson(const AssessmentConfiguration& configuration) {
    ordered_json out = ordered_json::object();
    out["schema_version"] = configuration.schema_version;
    out["project"] = ordered_json{{"name", configuration.project_name},
                                  {"assessment_id", configuration.assessment_id}};
    out["provenance"] = ordered_json{
        {"data_origin", configuration.provenance.data_origin},
        {"solver", configuration.provenance.solver},
        {"solver_version", configuration.provenance.solver_version},
        {"stress_recovery", configuration.provenance.stress_recovery},
        {"git_sha", configuration.provenance.git_sha},
        {"source_description", configuration.provenance.source_description},
        {"created_utc", configuration.provenance.created_utc}};
    out["geometry"] = ordered_json{{"plate_thickness_mm", configuration.geometry.plate_thickness_mm},
                                   {"hot_spot_type", configuration.geometry.hot_spot_type},
                                   {"joint_family", configuration.geometry.joint_family}};
    out["material"] = ordered_json{{"youngs_modulus_GPa", configuration.material.youngs_modulus_gpa},
                                   {"poisson_ratio", configuration.material.poisson_ratio},
                                   {"description", configuration.material.description}};
    ordered_json columns = ordered_json::object();
    for (const auto& mapping : configuration.stress_history.columns) {
        std::ostringstream key;
        key << std::setprecision(15) << mapping.ratio_to_thickness;
        columns[key.str()] = mapping.column_name;
    }
    out["stress_history"] = ordered_json{
        {"file", configuration.stress_history.file},
        {"time_column", configuration.stress_history.time_column},
        {"time_unit", configuration.stress_history.time_unit},
        {"stress_unit", configuration.stress_history.stress_unit},
        {"representation", toString(configuration.stress_history.representation)},
        {"columns", std::move(columns)}};
    out["extrapolation"] = ordered_json{
        {"method", configuration.extrapolation.method},
        {"reference_distances_ratio", configuration.extrapolation.reference_distances_ratio},
        {"rainflow_convention", configuration.extrapolation.rainflow_convention}};
    out["s_n"] = snToJson(configuration.sn);
    out["thickness_correction"] =
        ordered_json{{"t_ref_mm", configuration.thickness_correction.t_ref_mm},
                     {"n_t", configuration.thickness_correction.n_t}};
    ordered_json intervals = ordered_json::array();
    for (const auto& interval : configuration.robustness.intervals) {
        intervals.push_back(ordered_json{{"ratio", interval.nominal},
                                         {"nominal", interval.nominal},
                                         {"lower", interval.lower},
                                         {"upper", interval.upper},
                                         {"enabled", interval.enabled}});
    }
    out["robustness"] = ordered_json{{"enabled", configuration.robustness.enabled},
                                     {"samples_per_axis", configuration.robustness.samples_per_axis},
                                     {"intervals", std::move(intervals)},
                                     {"notes", configuration.robustness.notes}};
    return out;
}

nlohmann::ordered_json resultToJson(const AssessmentResult& result) {
    ordered_json out = ordered_json::object();
    out["schema"] = "hsa-uq-result/1.0";
    out["assessment"] = ordered_json{
        {"assessment_id", result.assessment_id},
        {"project_name", result.configuration.project_name},
        {"primary_method", result.primary_method},
        {"sample_count", result.sample_count},
        {"dataset_path", result.dataset_path},
        {"configuration_path", result.configuration_path},
        {"configuration_sha256", result.configuration_sha256},
        {"dataset_sha256", result.dataset_sha256}};
    out["configuration"] = configurationToJson(result.configuration);

    ordered_json methods = ordered_json::array();
    for (const auto& method : result.methods) {
        const auto& pipeline = method.pipeline;
        ordered_json item = ordered_json::object();
        item["method"] = method.method;
        item["reference_ratios"] = pipeline.reference_ratios;
        item["weights"] = weightsToJson(pipeline.weights);
        item["hot_spot"] = ordered_json{
            {"max_uncorrected_mpa", pipeline.max_hot_spot_uncorrected_mpa},
            {"min_uncorrected_mpa", pipeline.min_hot_spot_uncorrected_mpa},
            {"max_corrected_mpa", pipeline.max_hot_spot_corrected_mpa},
            {"min_corrected_mpa", pipeline.min_hot_spot_corrected_mpa},
            {"range_uncorrected_mpa", pipeline.hot_spot_range_uncorrected_mpa},
            {"range_corrected_mpa", pipeline.hot_spot_range_corrected_mpa},
            {"thickness_factor", pipeline.thickness_factor},
            {"time_at_max_s", pipeline.time_at_max_hot_spot_s},
            {"time_at_min_s", pipeline.time_at_min_hot_spot_s},
            {"reference_stress_at_max_mpa", pipeline.reference_stress_at_max_mpa},
            {"reference_stress_at_min_mpa", pipeline.reference_stress_at_min_mpa}};
        item["rainflow"] = histogramToJson(pipeline.histogram);
        item["damage"] = damageToJson(pipeline.damage);
        methods.push_back(std::move(item));
    }
    out["methods"] = std::move(methods);

    out["comparison"] = ordered_json{
        {"available", result.comparison().available},
        {"linear_hot_spot_range_mpa", result.comparison().linear_hot_spot_range_mpa},
        {"quadratic_hot_spot_range_mpa", result.comparison().quadratic_hot_spot_range_mpa},
        {"sigma_difference_mpa", result.comparison().sigma_difference_mpa},
        {"sigma_relative_difference_percent", result.comparison().sigma_relative_difference_percent},
        {"linear_damage", result.comparison().linear_damage},
        {"quadratic_damage", result.comparison().quadratic_damage},
        {"damage_difference", result.comparison().damage_difference},
        {"damage_relative_difference_percent",
         result.comparison().damage_relative_difference_percent}};

    ordered_json robustness = ordered_json::array();
    for (const auto& study : result.robustness) robustness.push_back(robustnessToJson(study));
    out["robustness"] = std::move(robustness);
    out["warnings"] = result.warnings;
    out["software"] = ordered_json{{"name", "HSA-UQ"},
                                   {"version", result.software_version},
                                   {"compiler", result.compiler},
                                   {"build_type", result.build_type},
                                   {"standard", "C++20"}};
    return out;
}

Result<void> writeJsonFile(const std::filesystem::path& path,
                           const nlohmann::json& document) {
    std::ofstream stream(path, std::ios::binary);
    if (!stream) {
        return fail<void>(ErrorCode::InternalError, "Could not open output file for writing",
                          path.string());
    }
    stream << document.dump(2) << '\n';
    if (!stream) {
        return fail<void>(ErrorCode::InternalError, "Failed while writing output file",
                          path.string());
    }
    return success();
}

Result<void> writeResultCsvFiles(const AssessmentResult& result,
                                 const std::filesystem::path& directory) {
    std::error_code ec;
    std::filesystem::create_directories(directory, ec);
    if (ec) {
        return fail<void>(ErrorCode::InternalError,
                          "Could not create output directory for CSV export: " + ec.message(),
                          directory.string());
    }
    for (const auto& method : result.methods) {
        {
            std::ofstream stream(directory / ("cycle_histogram_" + method.method + ".csv"),
                                 std::ios::binary);
            if (!stream) {
                return fail<void>(ErrorCode::InternalError, "Could not write cycle histogram CSV");
            }
            stream << "range_mpa,mean_mpa,cycles,full_cycles,half_cycles\n";
            stream << std::setprecision(17);
            for (const auto& bin : method.pipeline.histogram.bins) {
                stream << bin.range_mpa << ',' << bin.mean_mpa << ',' << bin.cycles << ','
                       << bin.full_cycles << ',' << bin.half_cycles << '\n';
            }
        }
        {
            std::ofstream stream(directory / ("damage_" + method.method + ".csv"), std::ios::binary);
            if (!stream) {
                return fail<void>(ErrorCode::InternalError, "Could not write damage CSV");
            }
            stream << "range_mpa,mean_mpa,cycles,fatigue_life,contribution,branch\n";
            stream << std::setprecision(17);
            for (const auto& bin : method.pipeline.damage.per_bin) {
                stream << bin.range_mpa << ',' << bin.mean_mpa << ',' << bin.cycles << ','
                       << bin.fatigue_life << ',' << bin.contribution << ',' << bin.branch
                       << '\n';
            }
        }
    }
    return success();
}

Result<void> writeHotSpotHistoryCsv(const StressDataset& dataset,
                                    const AssessmentResult& result,
                                    const std::filesystem::path& directory) {
    std::error_code ec;
    std::filesystem::create_directories(directory, ec);
    if (ec) {
        return fail<void>(ErrorCode::InternalError,
                          "Could not create output directory for history export: " + ec.message(),
                          directory.string());
    }
    for (const auto& method : result.methods) {
        std::ofstream stream(directory / ("hot_spot_history_" + method.method + ".csv"),
                             std::ios::binary);
        if (!stream) {
            return fail<void>(ErrorCode::InternalError, "Could not write hot-spot history CSV");
        }
        stream << "time_s,hot_spot_uncorrected_mpa,hot_spot_corrected_mpa\n";
        stream << std::setprecision(17);
        for (std::size_t i = 0; i < dataset.sampleCount(); ++i) {
            stream << dataset.time()[i] << ',' << method.pipeline.hot_spot_uncorrected_mpa[i] << ','
                   << method.pipeline.hot_spot_corrected_mpa[i] << '\n';
        }
    }
    return success();
}

} // namespace hsa
