#pragma once

#include "hsa/pipeline.hpp"

#include <string>
#include <vector>

namespace hsa {

struct DistanceInterval {
    double nominal{0.0};
    double lower{0.0};
    double upper{0.0};
    bool enabled{true};

    [[nodiscard]] bool isNominalOnly() const {
        return lower == nominal && upper == nominal;
    }
};

struct RobustnessOptions {
    int samples_per_axis{3};
    bool include_corners{true};
};

struct RobustnessSample {
    std::vector<double> reference_ratios;
    bool nominal{false};
    bool corner{false};
    double max_hot_spot_mpa{0.0};
    double min_hot_spot_mpa{0.0};
    double hot_spot_range_mpa{0.0};
    double damage{0.0};
    double total_cycles{0.0};
};

struct RobustnessResult {
    bool enabled{false};
    std::vector<DistanceInterval> intervals;
    RobustnessSample nominal;
    std::vector<RobustnessSample> samples;
    double sampled_damage_min{0.0};
    double sampled_damage_max{0.0};
    double corner_damage_min{0.0};
    double corner_damage_max{0.0};
    double sampled_stress_range_min{0.0};
    double sampled_stress_range_max{0.0};
    double corner_stress_min{0.0};
    double corner_stress_max{0.0};
    bool stress_containment_ok{true};
    bool damage_containment_ok{true};
    bool nominal_inside_sampled_damage{true};
    double max_stress_containment_violation_mpa{0.0};
    std::vector<std::string> warnings;
};

class RobustnessStudy {
public:
    [[nodiscard]] static Result<RobustnessResult> run(
        const StressDataset& dataset,
        const ExtrapolationStrategy& strategy,
        const std::vector<DistanceInterval>& intervals,
        const SNCurve& curve,
        const ThicknessCorrection& thickness,
        double plateThicknessMm,
        RainflowConvention rainflowConvention,
        const RobustnessOptions& options,
        bool inputIsReversals = false);
};

} // namespace hsa
