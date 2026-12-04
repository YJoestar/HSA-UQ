#pragma once

#include "hsa/rainflow.hpp"
#include "hsa/sn_curve.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace hsa {

struct DamageContribution {
    double range_mpa{0.0};
    double mean_mpa{0.0};
    double cycles{0.0};
    double fatigue_life{0.0};
    double contribution{0.0};
    std::string branch;
    bool contributes{false};
};

struct DamageResult {
    double total_damage{0.0};
    double total_cycles{0.0};
    double cycles_below_cutoff{0.0};
    bool critical{false};
    std::vector<DamageContribution> per_bin;
    FatigueConvention convention{FatigueConvention::VariableAmplitude};
};

class MinerDamageCalculator {
public:
    [[nodiscard]] DamageResult compute(const CycleHistogram& histogram,
                                       const SNCurve& curve) const;
};

} // namespace hsa
