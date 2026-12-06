#pragma once

#include "hsa/result.hpp"

#include <cstdint>
#include <limits>
#include <string>
#include <vector>
#include <unordered_map>
#include <cmath>

namespace hsa {

enum class FEAStatus {
    Pending,
    Running,
    Completed,
    Failed,
    Skipped,
};

enum class FEMeshDensity { Coarse, Medium, Refined };

struct FEAStressSample {
    double ratio_to_thickness{0.0};
    double x_mm{0.0};
    double y_mm{0.0};
    double z_mm{0.0};
    int node_tag{0};
    double s11_mpa{0.0};
    double s22_mpa{0.0};
    double s33_mpa{0.0};
    double s12_mpa{0.0};
    double s13_mpa{0.0};
    double s23_mpa{0.0};

    [[nodiscard]] double normalStressMPa(double nx, double ny, double nz) const;
};

// ---------------------------------------------------------------------------
// Full FRD result data structures (nodes, elements, displacements, stress)
// ---------------------------------------------------------------------------

struct FEANode {
    int id{0};
    double x{0.0};
    double y{0.0};
    double z{0.0};
};

struct FEAElement {
    int id{0};
    int type{0};              // CalculiX element type code (4 = C3D20R)
    std::vector<int> connectivity;  // node IDs in CalculiX ordering
};

struct FEADisplacement {
    int node_id{0};
    double ux{0.0};
    double uy{0.0};
    double uz{0.0};

    [[nodiscard]] double magnitude() const {
        return std::sqrt(ux * ux + uy * uy + uz * uz);
    }
};

struct FEAStressResult {
    int node_id{0};           // nodal (extrapolated) stress location
    double s11_mpa{0.0};
    double s22_mpa{0.0};
    double s33_mpa{0.0};
    double s12_mpa{0.0};
    double s13_mpa{0.0};
    double s23_mpa{0.0};

    [[nodiscard]] double vonMisesMPa() const {
        const double s11 = s11_mpa, s22 = s22_mpa, s33 = s33_mpa;
        const double s12 = s12_mpa, s23 = s23_mpa, s13 = s13_mpa;
        return std::sqrt(0.5 * ((s11 - s22) * (s11 - s22) +
                                (s22 - s33) * (s22 - s33) +
                                (s33 - s11) * (s33 - s11)) +
                         3.0 * (s12 * s12 + s23 * s23 + s13 * s13));
    }

    [[nodiscard]] double normalStressMPa(double nx, double ny, double nz) const {
        // sigma_n = n^T * sigma * n
        const double s11 = s11_mpa, s22 = s22_mpa, s33 = s33_mpa;
        const double s12 = s12_mpa, s23 = s23_mpa, s13 = s13_mpa;
        return nx * nx * s11 + ny * ny * s22 + nz * nz * s33 +
               2.0 * nx * ny * s12 + 2.0 * ny * nz * s23 + 2.0 * nz * nx * s13;
    }
};

// Complete FRD result set parsed from a single .frd file
struct FEAResultData {
    std::unordered_map<int, FEANode> nodes;
    std::unordered_map<int, FEAElement> elements;
    std::unordered_map<int, FEADisplacement> displacements;
    std::unordered_map<int, FEAStressResult> stresses;

    [[nodiscard]] std::size_t nodeCount() const { return nodes.size(); }
    [[nodiscard]] std::size_t elementCount() const { return elements.size(); }
    [[nodiscard]] std::size_t displacementCount() const { return displacements.size(); }
    [[nodiscard]] std::size_t stressCount() const { return stresses.size(); }

    [[nodiscard]] bool hasDisplacements() const { return !displacements.empty(); }
    [[nodiscard]] bool hasStress() const { return !stresses.empty(); }
    [[nodiscard]] bool hasElements() const { return !elements.empty(); }

    [[nodiscard]] double displacementMaxMagnitude() const {
        double maxMag = 0.0;
        for (const auto& [id, d] : displacements) {
            maxMag = std::max(maxMag, d.magnitude());
        }
        return maxMag;
    }

    [[nodiscard]] double stressMaxVonMises() const {
        double maxVM = 0.0;
        for (const auto& [id, s] : stresses) {
            maxVM = std::max(maxVM, s.vonMisesMPa());
        }
        return maxVM;
    }

    [[nodiscard]] double stressMinVonMises() const {
        double minVM = std::numeric_limits<double>::max();
        bool first = true;
        for (const auto& [id, s] : stresses) {
            if (first) { minVM = s.vonMisesMPa(); first = false; }
            minVM = std::min(minVM, s.vonMisesMPa());
        }
        return first ? 0.0 : minVM;
    }
};

struct FEARun {
    int run_number{0};
    FEMeshDensity mesh{FEMeshDensity::Medium};
    bool with_fillet{true};
    std::string method{"linear"};
    std::string distance{"nominal"};

    FEAStatus status{FEAStatus::Pending};
    std::string solver;
    std::string solver_version;
    int ccx_exit_code{-1};
    std::string ccx_stdout;
    std::string ccx_stderr;

    std::string inp_path;
    std::string frd_path;
    std::string sta_path;

    std::string inp_sha256;
    std::string frd_sha256;

    std::vector<FEAStressSample> stress_samples;
    double hot_spot_stress_mpa{0.0};

    // Full parsed result data
    FEAResultData result_data;

    std::vector<std::string> notes;
    std::vector<std::string> warnings;
};

struct FEAStudy {
    std::string title;
    std::string description;
    std::vector<FEARun> runs;

    [[nodiscard]] std::size_t completedCount() const;
    [[nodiscard]] std::size_t failedCount() const;
    [[nodiscard]] bool allComplete() const;
};

} // namespace hsa
