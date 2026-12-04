#pragma once

#include "hsa/damage.hpp"
#include "hsa/extrapolation.hpp"
#include "hsa/rainflow.hpp"
#include "hsa/sn_curve.hpp"
#include "hsa/stress_history.hpp"
#include "hsa/thickness.hpp"

#include <string>
#include <vector>

namespace hsa {

struct PipelineResult {
    std::string method;
    std::vector<double> reference_ratios;
    ExtrapolationWeights weights;
    std::vector<double> hot_spot_uncorrected_mpa;
    std::vector<double> hot_spot_corrected_mpa;
    double max_hot_spot_uncorrected_mpa{0.0};
    double min_hot_spot_uncorrected_mpa{0.0};
    double max_hot_spot_corrected_mpa{0.0};
    double min_hot_spot_corrected_mpa{0.0};
    double hot_spot_range_uncorrected_mpa{0.0};
    double hot_spot_range_corrected_mpa{0.0};
    double thickness_factor{1.0};
    double time_at_max_hot_spot_s{0.0};
    double time_at_min_hot_spot_s{0.0};
    std::vector<double> reference_stress_at_max_mpa;
    std::vector<double> reference_stress_at_min_mpa;
    CycleHistogram histogram;
    DamageResult damage;
};

[[nodiscard]] Result<PipelineResult> runPipeline(const StressDataset& dataset,
                                                 const ExtrapolationStrategy& strategy,
                                                 const std::vector<double>& reference_ratios,
                                                 const SNCurve& curve,
                                                 const ThicknessCorrection& thickness,
                                                 double plateThicknessMm,
                                                 RainflowConvention rainflowConvention,
                                                 bool inputIsReversals = false);

} // namespace hsa
