#include "hsa/robustness.hpp"

#include <algorithm>
#include <cmath>
#include <functional>
#include <limits>

namespace hsa {
namespace {

std::vector<double> axisSamples(const DistanceInterval& interval, int count) {
    if (!interval.enabled || interval.isNominalOnly() || count <= 1) {
        return {interval.nominal};
    }
    std::vector<double> values;
    values.reserve(static_cast<std::size_t>(count) + 1);
    for (int i = 0; i < count; ++i) {
        const double t = static_cast<double>(i) / static_cast<double>(count - 1);
        values.push_back(interval.lower + t * (interval.upper - interval.lower));
    }
    values.push_back(interval.nominal);
    std::sort(values.begin(), values.end());
    values.erase(std::unique(values.begin(), values.end(),
                             [](double a, double b) { return std::abs(a - b) < 1e-12; }),
                 values.end());
    return values;
}

std::vector<std::vector<double>> cartesian(const std::vector<DistanceInterval>& intervals,
                                           const RobustnessOptions& options) {
    std::vector<std::vector<double>> axes;
    axes.reserve(intervals.size());
    for (const auto& interval : intervals) {
        axes.push_back(axisSamples(interval, options.samples_per_axis));
    }
    std::vector<std::vector<double>> combinations;
    std::vector<double> current(axes.size());
    std::function<void(std::size_t)> expand = [&](std::size_t index) {
        if (index == axes.size()) {
            combinations.push_back(current);
            return;
        }
        for (double value : axes[index]) {
            current[index] = value;
            expand(index + 1);
        }
    };
    expand(0);
    return combinations;
}

bool isNominal(const std::vector<double>& values, const std::vector<DistanceInterval>& intervals) {
    for (std::size_t i = 0; i < values.size(); ++i) {
        if (std::abs(values[i] - intervals[i].nominal) > 1e-12) return false;
    }
    return true;
}

bool isCorner(const std::vector<double>& values, const std::vector<DistanceInterval>& intervals) {
    for (std::size_t i = 0; i < values.size(); ++i) {
        if (!intervals[i].enabled || intervals[i].isNominalOnly()) {
            if (std::abs(values[i] - intervals[i].nominal) > 1e-12) return false;
            continue;
        }
        const double lo = intervals[i].lower;
        const double hi = intervals[i].upper;
        if (std::abs(values[i] - lo) > 1e-12 && std::abs(values[i] - hi) > 1e-12) return false;
    }
    return true;
}

void updateRange(double value, double& minimum, double& maximum, bool& initialized) {
    if (!initialized) {
        minimum = value;
        maximum = value;
        initialized = true;
    } else {
        minimum = std::min(minimum, value);
        maximum = std::max(maximum, value);
    }
}

} // namespace

Result<RobustnessResult> RobustnessStudy::run(
    const StressDataset& dataset, const ExtrapolationStrategy& strategy,
    const std::vector<DistanceInterval>& intervals, const SNCurve& curve,
    const ThicknessCorrection& thickness, double plateThicknessMm,
    RainflowConvention rainflowConvention, const RobustnessOptions& options,
    bool inputIsReversals) {
    if (intervals.empty()) {
        return fail<RobustnessResult>(ErrorCode::ConfigurationError,
                                      "Robustness study has no reference-distance intervals");
    }
    if (strategy.requiredPointCount() != intervals.size()) {
        return fail<RobustnessResult>(ErrorCode::ConfigurationError,
                                      "Robustness interval count does not match extrapolation method");
    }
    for (const auto& interval : intervals) {
        if (!std::isfinite(interval.nominal) || !std::isfinite(interval.lower) ||
            !std::isfinite(interval.upper)) {
            return fail<RobustnessResult>(ErrorCode::ConfigurationError,
                                          "Non-finite robustness interval");
        }
        if (!(interval.lower > 0.0) || !(interval.upper >= interval.lower)) {
            return fail<RobustnessResult>(ErrorCode::ConfigurationError,
                                          "Invalid robustness interval bounds");
        }
        if (interval.nominal < interval.lower || interval.nominal > interval.upper) {
            return fail<RobustnessResult>(ErrorCode::ConfigurationError,
                                          "Nominal reference distance lies outside its interval");
        }
    }
    if (options.samples_per_axis < 1) {
        return fail<RobustnessResult>(ErrorCode::ConfigurationError,
                                      "Robustness sampling count must be at least one");
    }

    auto combinations = cartesian(intervals, options);

    RobustnessResult result;
    result.enabled = true;
    result.intervals = intervals;

    const std::size_t sampleCount = dataset.sampleCount();
    std::vector<double> cornerMin(sampleCount, std::numeric_limits<double>::infinity());
    std::vector<double> cornerMax(sampleCount, -std::numeric_limits<double>::infinity());
    bool haveCorners = false;
    bool initializedDamage = false;
    bool initializedStressRange = false;

    struct Evaluated {
        RobustnessSample summary;
        std::vector<double> history;
    };
    std::vector<Evaluated> evaluated;
    evaluated.reserve(combinations.size());

    for (const auto& combination : combinations) {
        auto pipeline = runPipeline(dataset, strategy, combination, curve, thickness,
                                    plateThicknessMm, rainflowConvention, inputIsReversals);
        if (!pipeline) return pipeline.error();
        const auto& value = pipeline.value();

        RobustnessSample summary;
        summary.reference_ratios = combination;
        summary.nominal = isNominal(combination, intervals);
        summary.corner = isCorner(combination, intervals);
        summary.max_hot_spot_mpa = value.max_hot_spot_corrected_mpa;
        summary.min_hot_spot_mpa = value.min_hot_spot_corrected_mpa;
        summary.hot_spot_range_mpa = value.hot_spot_range_corrected_mpa;
        summary.damage = value.damage.total_damage;
        summary.total_cycles = value.histogram.total_cycles;

        if (summary.corner) {
            haveCorners = true;
            for (std::size_t i = 0; i < sampleCount; ++i) {
                cornerMin[i] = std::min(cornerMin[i], value.hot_spot_corrected_mpa[i]);
                cornerMax[i] = std::max(cornerMax[i], value.hot_spot_corrected_mpa[i]);
            }
        }

        updateRange(summary.damage, result.sampled_damage_min, result.sampled_damage_max,
                    initializedDamage);
        updateRange(summary.hot_spot_range_mpa, result.sampled_stress_range_min,
                    result.sampled_stress_range_max, initializedStressRange);
        if (summary.nominal) result.nominal = summary;
        evaluated.push_back(Evaluated{summary, value.hot_spot_corrected_mpa});
        result.samples.push_back(summary);
    }

    bool initializedCornerDamage = false;
    for (const auto& item : evaluated) {
        if (!item.summary.corner) continue;
        updateRange(item.summary.damage, result.corner_damage_min, result.corner_damage_max,
                    initializedCornerDamage);
        updateRange(item.summary.hot_spot_range_mpa, result.corner_stress_min,
                    result.corner_stress_max, initializedCornerDamage);
    }

    if (!haveCorners) {
        result.warnings.push_back("No corner combinations were evaluated.");
    }

    for (const auto& item : evaluated) {
        for (std::size_t i = 0; i < sampleCount; ++i) {
            const double value = item.history[i];
            const double scale = std::max({1.0, std::abs(cornerMin[i]), std::abs(cornerMax[i])});
            const double tolerance = 1e-9 * scale;
            if (value < cornerMin[i] - tolerance) {
                result.stress_containment_ok = false;
                result.max_stress_containment_violation_mpa =
                    std::max(result.max_stress_containment_violation_mpa,
                             cornerMin[i] - value);
            }
            if (value > cornerMax[i] + tolerance) {
                result.stress_containment_ok = false;
                result.max_stress_containment_violation_mpa =
                    std::max(result.max_stress_containment_violation_mpa,
                             value - cornerMax[i]);
            }
        }
    }

    if (!result.stress_containment_ok) {
        result.warnings.push_back(
            "Sampled hot-spot stresses are not enclosed by the corner envelope. This is "
            "possible because the extrapolation weights are nonlinear functions of the "
            "reference distances; it is not a rigorous interval bound.");
    }

    result.damage_containment_ok = result.sampled_damage_min <= result.sampled_damage_max;
    result.nominal_inside_sampled_damage =
        result.nominal.damage >= result.sampled_damage_min - 1e-15 &&
        result.nominal.damage <= result.sampled_damage_max + 1e-15;
    if (!result.nominal_inside_sampled_damage) {
        result.warnings.push_back("Nominal damage lies outside the sampled damage range.");
    }
    result.warnings.push_back(
        "Sampled damage bounds are a deterministic sensitivity range, not physical uncertainty "
        "and not a rigorous interval propagation through rainflow counting.");

    return ok(std::move(result));
}

} // namespace hsa
