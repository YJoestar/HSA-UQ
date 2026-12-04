#include "hsa/configuration_json.hpp"
#include "hsa/version.hpp"

#include <cmath>
#include <fstream>
#include <sstream>

namespace hsa {
namespace {

using json = nlohmann::json;

std::string context(const std::string& base, const std::string& key) {
    return base.empty() ? key : base + "." + key;
}

Result<const json*> requireObject(const json& parent, const std::string& key,
                                  const std::string& base) {
    const std::string where = context(base, key);
    if (!parent.contains(key)) {
        return fail<const json*>(ErrorCode::SchemaError, "Missing mandatory object", where);
    }
    if (!parent.at(key).is_object()) {
        return fail<const json*>(ErrorCode::SchemaError, "Expected a JSON object", where);
    }
    return ok(&parent.at(key));
}

Result<const json*> requireArray(const json& parent, const std::string& key,
                                 const std::string& base) {
    const std::string where = context(base, key);
    if (!parent.contains(key)) {
        return fail<const json*>(ErrorCode::SchemaError, "Missing mandatory array", where);
    }
    if (!parent.at(key).is_array()) {
        return fail<const json*>(ErrorCode::SchemaError, "Expected a JSON array", where);
    }
    return ok(&parent.at(key));
}

Result<std::string> requireString(const json& parent, const std::string& key,
                                  const std::string& base) {
    const std::string where = context(base, key);
    if (!parent.contains(key)) {
        return fail<std::string>(ErrorCode::SchemaError, "Missing mandatory field", where);
    }
    if (!parent.at(key).is_string()) {
        return fail<std::string>(ErrorCode::SchemaError, "Expected a string", where);
    }
    const std::string value = parent.at(key).get<std::string>();
    if (value.empty()) {
        return fail<std::string>(ErrorCode::SchemaError, "Field must not be empty", where);
    }
    return ok(value);
}

Result<double> requireNumber(const json& parent, const std::string& key,
                             const std::string& base) {
    const std::string where = context(base, key);
    if (!parent.contains(key)) {
        return fail<double>(ErrorCode::SchemaError, "Missing mandatory field", where);
    }
    if (!parent.at(key).is_number()) {
        return fail<double>(ErrorCode::SchemaError, "Expected a number", where);
    }
    const double value = parent.at(key).get<double>();
    if (!std::isfinite(value)) {
        return fail<double>(ErrorCode::SchemaError, "Number must be finite", where);
    }
    return ok(value);
}

Result<bool> optionalBool(const json& parent, const std::string& key,
                          const std::string& base, bool fallback) {
    if (!parent.contains(key)) return ok(fallback);
    if (!parent.at(key).is_boolean()) {
        return fail<bool>(ErrorCode::SchemaError, "Expected a boolean", context(base, key));
    }
    return ok(parent.at(key).get<bool>());
}

Result<int> optionalInt(const json& parent, const std::string& key,
                        const std::string& base, int fallback) {
    if (!parent.contains(key)) return ok(fallback);
    if (!parent.at(key).is_number_integer()) {
        return fail<int>(ErrorCode::SchemaError, "Expected an integer", context(base, key));
    }
    return ok(parent.at(key).get<int>());
}

Result<std::string> optionalString(const json& parent, const std::string& key,
                                   const std::string& base, const std::string& fallback = {}) {
    if (!parent.contains(key)) return ok(fallback);
    if (!parent.at(key).is_string()) {
        return fail<std::string>(ErrorCode::SchemaError, "Expected a string", context(base, key));
    }
    return ok(parent.at(key).get<std::string>());
}

Result<double> optionalNumber(const json& parent, const std::string& key,
                              const std::string& base, double fallback) {
    if (!parent.contains(key)) return ok(fallback);
    return requireNumber(parent, key, base);
}

Result<double> parseRatioKey(const std::string& key) {
    try {
        std::size_t consumed = 0;
        const double value = std::stod(key, &consumed);
        if (consumed != key.size() || !std::isfinite(value) || value <= 0.0) {
            return fail<double>(ErrorCode::SchemaError, "Invalid reference-distance ratio key",
                                key);
        }
        return ok(value);
    } catch (const std::exception&) {
        return fail<double>(ErrorCode::SchemaError, "Invalid reference-distance ratio key", key);
    }
}

} // namespace

Result<AssessmentConfiguration> parseConfigurationJson(const nlohmann::json& document,
                                                        const std::string& sourceLabel) {
    if (!document.is_object()) {
        return fail<AssessmentConfiguration>(ErrorCode::SchemaError,
                                             "Configuration root must be a JSON object",
                                             sourceLabel);
    }

    AssessmentConfiguration config;
    config.configuration_source = sourceLabel;

    auto schemaVersion = requireString(document, "schema_version", "");
    if (!schemaVersion) return schemaVersion.error();
    config.schema_version = schemaVersion.value();
    if (config.schema_version != kSchemaVersion) {
        return fail<AssessmentConfiguration>(ErrorCode::SchemaError,
                                             "Unsupported schema version", config.schema_version);
    }

    auto project = requireObject(document, "project", "");
    if (!project) return project.error();
    auto projectName = requireString(*project.value(), "name", "project");
    if (!projectName) return projectName.error();
    config.project_name = projectName.value();
    auto assessmentId = optionalString(*project.value(), "assessment_id", "project");
    if (!assessmentId) return assessmentId.error();
    config.assessment_id = assessmentId.value();

    auto provenance = requireObject(document, "provenance", "");
    if (!provenance) return provenance.error();
    auto value = requireString(*provenance.value(), "data_origin", "provenance");
    if (!value) return value.error();
    config.provenance.data_origin = value.value();
    value = requireString(*provenance.value(), "solver", "provenance");
    if (!value) return value.error();
    config.provenance.solver = value.value();
    value = requireString(*provenance.value(), "solver_version", "provenance");
    if (!value) return value.error();
    config.provenance.solver_version = value.value();
    value = requireString(*provenance.value(), "stress_recovery", "provenance");
    if (!value) return value.error();
    config.provenance.stress_recovery = value.value();
    value = requireString(*provenance.value(), "git_sha", "provenance");
    if (!value) return value.error();
    config.provenance.git_sha = value.value();
    value = optionalString(*provenance.value(), "source_description", "provenance");
    if (!value) return value.error();
    config.provenance.source_description = value.value();
    value = optionalString(*provenance.value(), "created_utc", "provenance");
    if (!value) return value.error();
    config.provenance.created_utc = value.value();

    auto geometry = requireObject(document, "geometry", "");
    if (!geometry) return geometry.error();
    auto number = requireNumber(*geometry.value(), "plate_thickness_mm", "geometry");
    if (!number) return number.error();
    config.geometry.plate_thickness_mm = number.value();
    value = requireString(*geometry.value(), "hot_spot_type", "geometry");
    if (!value) return value.error();
    config.geometry.hot_spot_type = value.value();
    value = optionalString(*geometry.value(), "joint_family", "geometry", "welded_plate");
    if (!value) return value.error();
    config.geometry.joint_family = value.value();

    auto material = requireObject(document, "material", "");
    if (!material) return material.error();
    auto meta = material.value();
    if (meta->contains("youngs_modulus_GPa")) {
        number = requireNumber(*meta, "youngs_modulus_GPa", "material");
    } else {
        number = requireNumber(*meta, "youngs_modulus_gpa", "material");
    }
    if (!number) return number.error();
    config.material.youngs_modulus_gpa = number.value();
    number = requireNumber(*meta, "poisson_ratio", "material");
    if (!number) return number.error();
    config.material.poisson_ratio = number.value();
    value = optionalString(*meta, "description", "material");
    if (!value) return value.error();
    config.material.description = value.value();

    auto history = requireObject(document, "stress_history", "");
    if (!history) return history.error();
    value = requireString(*history.value(), "file", "stress_history");
    if (!value) return value.error();
    config.stress_history.file = value.value();
    value = requireString(*history.value(), "time_column", "stress_history");
    if (!value) return value.error();
    config.stress_history.time_column = value.value();
    value = optionalString(*history.value(), "time_unit", "stress_history", "s");
    if (!value) return value.error();
    config.stress_history.time_unit = value.value();
    value = requireString(*history.value(), "stress_unit", "stress_history");
    if (!value) return value.error();
    config.stress_history.stress_unit = value.value();
    value = optionalString(*history.value(), "representation", "stress_history", "sampled");
    if (!value) return value.error();
    auto representation = parseRepresentation(value.value());
    if (!representation) return representation.error();
    config.stress_history.representation = representation.value();

    auto columns = requireObject(*history.value(), "columns", "stress_history");
    if (!columns) return columns.error();
    for (auto it = columns.value()->begin(); it != columns.value()->end(); ++it) {
        auto ratio = parseRatioKey(it.key());
        if (!ratio) return ratio.error();
        if (!it.value().is_string() || it.value().get<std::string>().empty()) {
            return fail<AssessmentConfiguration>(ErrorCode::SchemaError,
                                                 "Column mapping must be a non-empty string",
                                                 "stress_history.columns." + it.key());
        }
        config.stress_history.columns.push_back(
            StressColumnMapping{ratio.value(), it.value().get<std::string>()});
    }

    auto extrapolation = requireObject(document, "extrapolation", "");
    if (!extrapolation) return extrapolation.error();
    if (extrapolation.value()->contains("weights")) {
        return fail<AssessmentConfiguration>(
            ErrorCode::SchemaError,
            "User-supplied extrapolation weights are not accepted; weights are derived from "
            "the method and reference distances");
    }
    value = requireString(*extrapolation.value(), "method", "extrapolation");
    if (!value) return value.error();
    config.extrapolation.method = value.value();
    auto distanceArray = requireArray(*extrapolation.value(), "reference_distances_ratio",
                                      "extrapolation");
    if (!distanceArray) return distanceArray.error();
    for (const auto& item : *distanceArray.value()) {
        if (!item.is_number()) {
            return fail<AssessmentConfiguration>(ErrorCode::SchemaError,
                                                 "Reference distance must be a number",
                                                 "extrapolation.reference_distances_ratio");
        }
        config.extrapolation.reference_distances_ratio.push_back(item.get<double>());
    }
    value = optionalString(*extrapolation.value(), "rainflow_convention", "extrapolation",
                           "thesis_four_point");
    if (!value) return value.error();
    config.extrapolation.rainflow_convention = value.value();

    auto sn = requireObject(document, "s_n", "");
    if (!sn) return sn.error();
    number = requireNumber(*sn.value(), "fatigue_class_mpa", "s_n");
    if (!number) return number.error();
    config.sn.fatigue_class_mpa = number.value();
    number = requireNumber(*sn.value(), "m1", "s_n");
    if (!number) return number.error();
    config.sn.m1 = number.value();
    number = requireNumber(*sn.value(), "m2", "s_n");
    if (!number) return number.error();
    config.sn.m2 = number.value();
    if (sn.value()->contains("N_knee")) {
        number = requireNumber(*sn.value(), "N_knee", "s_n");
    } else {
        number = requireNumber(*sn.value(), "n_knee", "s_n");
    }
    if (!number) return number.error();
    config.sn.n_knee = number.value();
    if (sn.value()->contains("N_cut")) {
        number = requireNumber(*sn.value(), "N_cut", "s_n");
    } else {
        number = requireNumber(*sn.value(), "n_cut", "s_n");
    }
    if (!number) return number.error();
    config.sn.n_cut = number.value();
    number = optionalNumber(*sn.value(), "N_C", "s_n", 2.0e6);
    if (!number) return number.error();
    config.sn.n_c = number.value();
    value = requireString(*sn.value(), "convention", "s_n");
    if (!value) return value.error();
    auto convention = parseFatigueConvention(value.value());
    if (!convention) return convention.error();
    config.sn.convention = convention.value();

    auto thickness = requireObject(document, "thickness_correction", "");
    if (!thickness) return thickness.error();
    number = requireNumber(*thickness.value(), "t_ref_mm", "thickness_correction");
    if (!number) return number.error();
    config.thickness_correction.t_ref_mm = number.value();
    number = requireNumber(*thickness.value(), "n_t", "thickness_correction");
    if (!number) return number.error();
    config.thickness_correction.n_t = number.value();

    if (document.contains("robustness")) {
        auto robustness = requireObject(document, "robustness", "");
        if (!robustness) return robustness.error();
        auto enabled = optionalBool(*robustness.value(), "enabled", "robustness", false);
        if (!enabled) return enabled.error();
        config.robustness.enabled = enabled.value();
        auto samples = optionalInt(*robustness.value(), "samples_per_axis", "robustness", 3);
        if (!samples) return samples.error();
        config.robustness.samples_per_axis = samples.value();
        value = optionalString(*robustness.value(), "notes", "robustness");
        if (!value) return value.error();
        config.robustness.notes = value.value();

        if (robustness.value()->contains("intervals")) {
            const auto& intervals = robustness.value()->at("intervals");
            if (intervals.is_array()) {
                for (const auto& item : intervals) {
                    if (!item.is_object()) {
                        return fail<AssessmentConfiguration>(
                            ErrorCode::SchemaError, "Robustness interval must be an object",
                            "robustness.intervals");
                    }
                    DistanceInterval interval;
                    auto ratio = requireNumber(item, "ratio", "robustness.intervals");
                    if (!ratio) return ratio.error();
                    interval.nominal = ratio.value();
                    auto lower = requireNumber(item, "lower", "robustness.intervals");
                    if (!lower) return lower.error();
                    interval.lower = lower.value();
                    auto upper = requireNumber(item, "upper", "robustness.intervals");
                    if (!upper) return upper.error();
                    interval.upper = upper.value();
                    if (item.contains("nominal")) {
                        auto nominal = requireNumber(item, "nominal", "robustness.intervals");
                        if (!nominal) return nominal.error();
                        interval.nominal = nominal.value();
                    }
                    auto enabledInterval = optionalBool(item, "enabled", "robustness.intervals",
                                                        true);
                    if (!enabledInterval) return enabledInterval.error();
                    interval.enabled = enabledInterval.value();
                    config.robustness.intervals.push_back(interval);
                }
            } else if (intervals.is_object()) {
                for (auto it = intervals.begin(); it != intervals.end(); ++it) {
                    auto ratio = parseRatioKey(it.key());
                    if (!ratio) return ratio.error();
                    if (!it.value().is_object()) {
                        return fail<AssessmentConfiguration>(
                            ErrorCode::SchemaError, "Robustness interval must be an object",
                            "robustness.intervals." + it.key());
                    }
                    DistanceInterval interval;
                    interval.nominal = ratio.value();
                    const auto& object = it.value();
                    if (object.contains("nominal")) {
                        auto nominal = requireNumber(object, "nominal",
                                                     "robustness.intervals." + it.key());
                        if (!nominal) return nominal.error();
                        interval.nominal = nominal.value();
                    }
                    auto lower = requireNumber(object, "lower", "robustness.intervals." + it.key());
                    if (!lower) return lower.error();
                    interval.lower = lower.value();
                    auto upper = requireNumber(object, "upper", "robustness.intervals." + it.key());
                    if (!upper) return upper.error();
                    interval.upper = upper.value();
                    auto enabledInterval = optionalBool(object, "enabled",
                                                        "robustness.intervals." + it.key(), true);
                    if (!enabledInterval) return enabledInterval.error();
                    interval.enabled = enabledInterval.value();
                    config.robustness.intervals.push_back(interval);
                }
            } else {
                return fail<AssessmentConfiguration>(
                    ErrorCode::SchemaError, "robustness.intervals must be an array or object");
            }
        }
    }

    return ok(std::move(config));
}

Result<LoadedConfiguration> loadConfigurationFile(const std::filesystem::path& path) {
    std::ifstream stream(path, std::ios::binary);
    if (!stream) {
        return fail<LoadedConfiguration>(ErrorCode::InputDataError,
                                         "Could not open configuration file", path.string());
    }
    std::ostringstream buffer;
    buffer << stream.rdbuf();

    nlohmann::json document;
    try {
        document = nlohmann::json::parse(buffer.str());
    } catch (const nlohmann::json::parse_error& ex) {
        return fail<LoadedConfiguration>(ErrorCode::SchemaError,
                                         std::string("JSON parse error: ") + ex.what(),
                                         path.string());
    }

    auto configResult = parseConfigurationJson(document, path.string());
    if (!configResult) return configResult.error();

    LoadedConfiguration loaded;
    loaded.config = std::move(configResult.value());
    loaded.source = std::move(document);
    loaded.configurationPath = std::filesystem::absolute(path);

    std::filesystem::path dataset(loaded.config.stress_history.file);
    if (dataset.is_relative()) {
        dataset = loaded.configurationPath.parent_path() / dataset;
    }
    loaded.datasetPath = dataset.lexically_normal();

    return ok(std::move(loaded));
}

} // namespace hsa
