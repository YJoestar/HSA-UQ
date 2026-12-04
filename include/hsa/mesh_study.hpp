#pragma once

#include "hsa/configuration.hpp"
#include "hsa/result.hpp"

#include <string>
#include <vector>

namespace hsa {

struct MeshLevel {
    std::string name;
    double characteristic_size_mm{0.0};
    double hot_spot_stress_mpa{0.0};
    std::string provenance;
};

struct MeshStudyData {
    std::string title;
    std::string description;
    DataOrigin origin{DataOrigin::Synthetic};
    bool feaExecuted{false};
    std::string solver;
    std::string solverVersion;
    std::vector<MeshLevel> levels;
};

struct MeshLevelComparison {
    std::string name;
    double characteristic_size_mm{0.0};
    double hot_spot_stress_mpa{0.0};
    double relative_to_coarse_percent{0.0};
    double relative_to_previous_percent{0.0};
    bool monotonic_step{true};
};

struct GCIAnalysis {
    bool available{false};
    std::string reason;
    double refinement_ratio{0.0};
    double apparent_order{0.0};
    double gci_fine_percent{0.0};
    double gci_medium_percent{0.0};
    double extrapolated_value_mpa{0.0};
    double relative_extrapolation_error_percent{0.0};
    bool monotonic{false};
    bool equal_refinement_ratio{false};
    std::string safety_factor_note;
    std::vector<std::string> warnings;
};

struct MeshStudyResult {
    MeshStudyData data;
    std::vector<MeshLevelComparison> comparisons;
    bool monotonic{false};
    bool nonMonotonic{false};
    double coarse_to_fine_change_percent{0.0};
    GCIAnalysis gci;
    std::vector<std::string> notes;
};

class MeshStudyAnalyzer {
public:
    [[nodiscard]] static MeshStudyResult analyze(const MeshStudyData& data);
    [[nodiscard]] static GCIAnalysis gridConvergenceIndex(const std::vector<MeshLevel>& levels,
                                                          double safetyFactor = 1.25);
};

} // namespace hsa
