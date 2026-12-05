#pragma once

#include "hsa/result.hpp"

#include <cstdint>
#include <string>
#include <vector>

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
