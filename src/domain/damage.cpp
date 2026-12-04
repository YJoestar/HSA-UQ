#include "hsa/damage.hpp"

#include <cmath>

namespace hsa {

DamageResult MinerDamageCalculator::compute(const CycleHistogram& histogram,
                                            const SNCurve& curve) const {
    DamageResult result;
    result.convention = curve.parameters().convention;
    result.total_cycles = histogram.total_cycles;

    for (const auto& bin : histogram.bins) {
        DamageContribution contribution;
        contribution.range_mpa = bin.range_mpa;
        contribution.mean_mpa = bin.mean_mpa;
        contribution.cycles = bin.cycles;

        if (bin.cycles <= 0.0) {
            result.per_bin.push_back(contribution);
            continue;
        }

        const SNLife life = curve.evaluate(bin.range_mpa);
        contribution.fatigue_life = life.cycles_to_failure;
        contribution.branch = life.branchName;
        contribution.contributes = life.contributes;

        if (life.contributes && std::isfinite(life.cycles_to_failure) &&
            life.cycles_to_failure > 0.0) {
            contribution.contribution = bin.cycles / life.cycles_to_failure;
            result.total_damage += contribution.contribution;
        } else {
            result.cycles_below_cutoff += bin.cycles;
        }
        result.per_bin.push_back(contribution);
    }

    result.critical = result.total_damage >= 1.0;
    return result;
}

} // namespace hsa
