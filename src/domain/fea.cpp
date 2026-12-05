#include "hsa/fea.hpp"

#include <cmath>

namespace hsa {

double FEAStressSample::normalStressMPa(double nx, double ny, double nz) const {
    // sigma_n = n^T * sigma * n
    // Global stress tensor:
    // [S11 S12 S13]
    // [S12 S22 S23]
    // [S13 S23 S33]
    const double t1 = nx * (s11_mpa * nx + s12_mpa * ny + s13_mpa * nz);
    const double t2 = ny * (s12_mpa * nx + s22_mpa * ny + s23_mpa * nz);
    const double t3 = nz * (s13_mpa * nx + s23_mpa * ny + s33_mpa * nz);
    return nx * t1 + ny * t2 + nz * t3;
}

std::size_t FEAStudy::completedCount() const {
    std::size_t n = 0;
    for (const auto& run : runs) {
        if (run.status == FEAStatus::Completed) ++n;
    }
    return n;
}

std::size_t FEAStudy::failedCount() const {
    std::size_t n = 0;
    for (const auto& run : runs) {
        if (run.status == FEAStatus::Failed) ++n;
    }
    return n;
}

bool FEAStudy::allComplete() const {
    for (const auto& run : runs) {
        if (run.status != FEAStatus::Completed) return false;
    }
    return !runs.empty();
}

} // namespace hsa
