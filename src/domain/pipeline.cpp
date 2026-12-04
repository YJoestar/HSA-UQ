#include "hsa/pipeline.hpp"

#include <algorithm>
#include <cmath>
#include <iterator>

namespace hsa {

Result<PipelineResult> runPipeline(const StressDataset& dataset,
                                   const ExtrapolationStrategy& strategy,
                                   const std::vector<double>& reference_ratios,
                                   const SNCurve& curve,
                                   const ThicknessCorrection& thickness,
                                   double plateThicknessMm,
                                   RainflowConvention rainflowConvention,
                                   bool inputIsReversals) {
    auto weightsResult = strategy.computeWeights(reference_ratios);
    if (!weightsResult) return weightsResult.error();
    const auto& weights = weightsResult.value();

    const std::size_t count = dataset.sampleCount();
    PipelineResult result;
    result.method = strategy.id();
    result.reference_ratios = reference_ratios;
    result.weights = weights;
    result.hot_spot_uncorrected_mpa.assign(count, 0.0);

    for (std::size_t i = 0; i < reference_ratios.size(); ++i) {
        auto seriesResult = dataset.sampleAtRatio(reference_ratios[i]);
        if (!seriesResult) return seriesResult.error();
        const auto& series = seriesResult.value();
        for (std::size_t j = 0; j < count; ++j) {
            result.hot_spot_uncorrected_mpa[j] += weights.weights[i] * series[j];
        }
    }

    auto factor = thickness.factor(plateThicknessMm);
    if (!factor) return factor.error();
    result.thickness_factor = factor.value();
    result.hot_spot_corrected_mpa.resize(count);
    for (std::size_t i = 0; i < count; ++i) {
        result.hot_spot_corrected_mpa[i] =
            result.hot_spot_uncorrected_mpa[i] * result.thickness_factor;
    }

    const auto uncorrected = std::minmax_element(result.hot_spot_uncorrected_mpa.begin(),
                                                 result.hot_spot_uncorrected_mpa.end());
    const auto corrected = std::minmax_element(result.hot_spot_corrected_mpa.begin(),
                                               result.hot_spot_corrected_mpa.end());
    result.min_hot_spot_uncorrected_mpa = *uncorrected.first;
    result.max_hot_spot_uncorrected_mpa = *uncorrected.second;
    result.min_hot_spot_corrected_mpa = *corrected.first;
    result.max_hot_spot_corrected_mpa = *corrected.second;
    result.hot_spot_range_uncorrected_mpa =
        result.max_hot_spot_uncorrected_mpa - result.min_hot_spot_uncorrected_mpa;
    result.hot_spot_range_corrected_mpa =
        result.max_hot_spot_corrected_mpa - result.min_hot_spot_corrected_mpa;

    const auto maxIt = std::max_element(result.hot_spot_corrected_mpa.begin(),
                                        result.hot_spot_corrected_mpa.end());
    const auto minIt = std::min_element(result.hot_spot_corrected_mpa.begin(),
                                        result.hot_spot_corrected_mpa.end());
    const std::size_t maxIndex =
        static_cast<std::size_t>(std::distance(result.hot_spot_corrected_mpa.begin(), maxIt));
    const std::size_t minIndex =
        static_cast<std::size_t>(std::distance(result.hot_spot_corrected_mpa.begin(), minIt));
    result.time_at_max_hot_spot_s = dataset.time()[maxIndex];
    result.time_at_min_hot_spot_s = dataset.time()[minIndex];
    for (double ratio : reference_ratios) {
        auto series = dataset.sampleAtRatio(ratio);
        if (!series) return series.error();
        result.reference_stress_at_max_mpa.push_back(series.value()[maxIndex]);
        result.reference_stress_at_min_mpa.push_back(series.value()[minIndex]);
    }

    RainflowCounter counter(rainflowConvention);
    auto histogram = inputIsReversals
                         ? counter.countReversals(result.hot_spot_corrected_mpa)
                         : counter.countSamples(result.hot_spot_corrected_mpa);
    if (!histogram) return histogram.error();
    result.histogram = std::move(histogram.value());

    MinerDamageCalculator damageCalculator;
    result.damage = damageCalculator.compute(result.histogram, curve);

    return ok(std::move(result));
}

} // namespace hsa
