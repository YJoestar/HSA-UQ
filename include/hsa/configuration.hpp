#pragma once

#include "hsa/robustness.hpp"
#include "hsa/sn_curve.hpp"
#include "hsa/version.hpp"

#include <map>
#include <string>
#include <vector>

namespace hsa {

enum class DataOrigin { Analytical, Synthetic, CalculixFea, IndependentBenchmark, Experimental };
enum class HotSpotRepresentation { Sampled, Reversals };

[[nodiscard]] std::string toString(DataOrigin origin);
[[nodiscard]] Result<DataOrigin> parseDataOrigin(const std::string& value);
[[nodiscard]] std::string toString(HotSpotRepresentation representation);
[[nodiscard]] Result<HotSpotRepresentation> parseRepresentation(const std::string& value);

struct ProvenanceInfo {
    std::string data_origin;
    std::string solver;
    std::string solver_version;
    std::string stress_recovery;
    std::string git_sha;
    std::string source_description;
    std::string created_utc;
};

struct GeometryInfo {
    double plate_thickness_mm{10.0};
    std::string hot_spot_type{"a"};
    std::string joint_family{"welded_plate"};
};

struct MaterialInfo {
    double youngs_modulus_gpa{210.0};
    double poisson_ratio{0.3};
    std::string description;
};

struct StressColumnMapping {
    double ratio_to_thickness{0.0};
    std::string column_name;
};

struct StressHistorySpec {
    std::string file;
    std::string time_column;
    std::string time_unit{"s"};
    std::string stress_unit{"MPa"};
    std::vector<StressColumnMapping> columns;
    HotSpotRepresentation representation{HotSpotRepresentation::Sampled};

    [[nodiscard]] const std::string* columnForRatio(double ratio) const;
};

struct ExtrapolationSpec {
    std::string method{"linear_iiw"};
    std::vector<double> reference_distances_ratio;
    std::string rainflow_convention{"thesis_four_point"};
};

struct ThicknessSpec {
    double t_ref_mm{25.0};
    double n_t{0.2};
};

struct RobustnessSpec {
    bool enabled{false};
    int samples_per_axis{3};
    std::vector<DistanceInterval> intervals;
    std::string notes;
};

struct AssessmentConfiguration {
    std::string schema_version{"1.0"};
    std::string project_name;
    std::string assessment_id;
    ProvenanceInfo provenance;
    GeometryInfo geometry;
    MaterialInfo material;
    StressHistorySpec stress_history;
    ExtrapolationSpec extrapolation;
    SNParameters sn;
    ThicknessSpec thickness_correction;
    RobustnessSpec robustness;
    std::string configuration_source;

    [[nodiscard]] bool includesLinear() const;
    [[nodiscard]] bool includesQuadratic() const;
    [[nodiscard]] bool isComparison() const;
    [[nodiscard]] std::vector<double> requiredRatios() const;
    [[nodiscard]] const DistanceInterval* intervalFor(double ratio) const;
};

[[nodiscard]] Result<void> validateConfiguration(const AssessmentConfiguration& config,
                                                 const std::vector<std::string>& availableColumns);

[[nodiscard]] std::string suggestedAssessmentId(const std::string& projectName);

} // namespace hsa
