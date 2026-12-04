#include "hsa/mesh_study.hpp"

#include <algorithm>
#include <cmath>

namespace hsa {

MeshStudyResult MeshStudyAnalyzer::analyze(const MeshStudyData& data) {
    MeshStudyResult result;
    result.data = data;

    std::vector<MeshLevel> sorted = data.levels;
    std::sort(sorted.begin(), sorted.end(), [](const MeshLevel& a, const MeshLevel& b) {
        return a.characteristic_size_mm > b.characteristic_size_mm;
    });

    if (sorted.size() < 2) {
        result.notes.push_back("At least two mesh levels are required for a sensitivity study.");
        result.gci.reason = "Insufficient mesh levels.";
        return result;
    }

    const double coarse = sorted.front().hot_spot_stress_mpa;
    double previous = coarse;
    bool allIncreasing = true;
    bool allDecreasing = true;
    for (std::size_t i = 0; i < sorted.size(); ++i) {
        MeshLevelComparison comparison;
        comparison.name = sorted[i].name;
        comparison.characteristic_size_mm = sorted[i].characteristic_size_mm;
        comparison.hot_spot_stress_mpa = sorted[i].hot_spot_stress_mpa;
        comparison.relative_to_coarse_percent =
            coarse != 0.0 ? 100.0 * (sorted[i].hot_spot_stress_mpa - coarse) / coarse : 0.0;
        if (i > 0) {
            comparison.relative_to_previous_percent =
                previous != 0.0
                    ? 100.0 * (sorted[i].hot_spot_stress_mpa - previous) / previous
                    : 0.0;
            comparison.monotonic_step =
                (sorted[i].hot_spot_stress_mpa - previous) *
                        (sorted[1].hot_spot_stress_mpa - sorted[0].hot_spot_stress_mpa) >=
                    0.0;
            if (sorted[i].hot_spot_stress_mpa < previous) allIncreasing = false;
            if (sorted[i].hot_spot_stress_mpa > previous) allDecreasing = false;
        }
        previous = sorted[i].hot_spot_stress_mpa;
        result.comparisons.push_back(comparison);
    }

    result.monotonic = allIncreasing || allDecreasing;
    result.nonMonotonic = !result.monotonic;
    if (coarse != 0.0) {
        result.coarse_to_fine_change_percent =
            100.0 * (sorted.back().hot_spot_stress_mpa - coarse) / coarse;
    }
    if (result.nonMonotonic) {
        result.notes.push_back(
            "The mesh sequence is non-monotonic. Monotone convergence is not assumed and GCI "
            "is not reported as a meaningful result.");
    }
    result.gci = gridConvergenceIndex(sorted);
    return result;
}

GCIAnalysis MeshStudyAnalyzer::gridConvergenceIndex(const std::vector<MeshLevel>& levels,
                                                    double safetyFactor) {
    GCIAnalysis result;
    result.safety_factor_note = "Fs = " + std::to_string(safetyFactor);

    if (levels.size() != 3) {
        result.reason = "GCI requires exactly three mesh levels.";
        return result;
    }

    const double h1 = levels[0].characteristic_size_mm;
    const double h2 = levels[1].characteristic_size_mm;
    const double h3 = levels[2].characteristic_size_mm;
    const double f1 = levels[0].hot_spot_stress_mpa;
    const double f2 = levels[1].hot_spot_stress_mpa;
    const double f3 = levels[2].hot_spot_stress_mpa;

    if (!(h1 > h2 && h2 > h3 && h1 > 0.0 && h2 > 0.0 && h3 > 0.0)) {
        result.reason = "Mesh sizes must be strictly decreasing and positive.";
        return result;
    }
    if (!std::isfinite(f1) || !std::isfinite(f2) || !std::isfinite(f3)) {
        result.reason = "Mesh results contain non-finite values.";
        return result;
    }

    const double r21 = h2 / h1;
    const double r32 = h3 / h2;
    result.refinement_ratio = r21;
    result.equal_refinement_ratio = std::abs(r21 - r32) <= 0.05 * std::max(r21, r32);
    if (!result.equal_refinement_ratio) {
        result.reason =
            "Refinement ratios are not sufficiently uniform; the standard three-level GCI "
            "formula is not applied.";
        return result;
    }

    const double e21 = f2 - f1;
    const double e32 = f3 - f2;
    result.monotonic = (e21 * e32) > 0.0;
    if (!result.monotonic) {
        result.reason =
            "The mesh results are non-monotonic; observed convergence is not established.";
        return result;
    }
    if (std::abs(e32) < 1e-15 || std::abs(e21) < 1e-15) {
        result.reason = "Differences between mesh levels are too small to estimate an order.";
        return result;
    }

    const double ratio = std::abs(e32 / e21);
    if (!(ratio > 0.0) || !(r21 > 0.0)) {
        result.reason = "Invalid observed-order ratio.";
        return result;
    }
    const double p = std::log(ratio) / std::log(r21);
    result.apparent_order = p;
    if (!std::isfinite(p) || p <= 0.0) {
        result.reason = "Estimated observed order is not positive.";
        return result;
    }
    if (p > 5.0) {
        result.warnings.push_back(
            "Apparent order exceeds 5; this may indicate inconsistent refinement or "
            "non-asymptotic behaviour.");
    }

    const double denominator = std::pow(r21, p) - 1.0;
    if (!(denominator > 0.0) || f3 == 0.0) {
        result.reason = "GCI denominator is not positive.";
        return result;
    }

    result.gci_fine_percent =
        100.0 * safetyFactor * std::abs(e32 / f3) / denominator;
    result.gci_medium_percent =
        100.0 * safetyFactor * std::abs(e21 / f2) / denominator;
    result.extrapolated_value_mpa = f3 + (f3 - f2) / denominator;
    if (f3 != 0.0) {
        result.relative_extrapolation_error_percent =
            100.0 * std::abs(f3 - result.extrapolated_value_mpa) / std::abs(f3);
    }
    result.available = true;
    result.reason = "Three-level GCI computed under uniform-refinement and monotone-convergence assumptions.";
    result.warnings.push_back(
        "GCI characterises observed numerical convergence of this stress metric; it is not "
        "proof of physical accuracy.");
    return result;
}

} // namespace hsa
