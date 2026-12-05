#include "hsa/rainflow.hpp"

#include <algorithm>
#include <cmath>
#include <numeric>

namespace hsa {
namespace {

constexpr double kAggregationTolerance = 1e-9;

double rangeOf(double a, double b) { return std::abs(a - b); }

void addRecord(std::vector<CycleRecord>& records, double range, double mean, double weight,
               bool fullCycle) {
    CycleRecord record;
    record.range_mpa = range;
    record.mean_mpa = mean;
    record.weight = weight;
    record.full_cycle = fullCycle;
    records.push_back(record);
}

} // namespace

std::string toString(RainflowConvention convention) {
    switch (convention) {
    case RainflowConvention::ThesisFourPoint: return "thesis_four_point";
    case RainflowConvention::ConsecutiveHalfCycles: return "consecutive_half_cycles";
    }
    return "thesis_four_point";
}

Result<RainflowConvention> parseRainflowConvention(const std::string& value) {
    if (value == "thesis_four_point" || value == "four_point" || value == "amzallag_four_point") {
        return ok(RainflowConvention::ThesisFourPoint);
    }
    if (value == "consecutive_half_cycles") return ok(RainflowConvention::ConsecutiveHalfCycles);
    return fail<RainflowConvention>(
        ErrorCode::ConfigurationError,
        "Unsupported rainflow convention. Expected 'thesis_four_point' or 'consecutive_half_cycles'.",
        value);
}

CycleHistogram buildHistogram(std::vector<CycleRecord> records, RainflowConvention convention,
                              std::size_t reversalCount) {
    CycleHistogram histogram;
    histogram.records = std::move(records);
    histogram.convention = convention;
    histogram.reversal_count = reversalCount;

    std::vector<CycleRecord> sorted = histogram.records;
    std::sort(sorted.begin(), sorted.end(), [](const CycleRecord& a, const CycleRecord& b) {
        if (std::abs(a.range_mpa - b.range_mpa) > kAggregationTolerance) {
            return a.range_mpa < b.range_mpa;
        }
        return a.mean_mpa < b.mean_mpa;
    });

    for (const auto& record : sorted) {
        const bool sameBin = !histogram.bins.empty() &&
                             std::abs(histogram.bins.back().range_mpa - record.range_mpa) <=
                                 kAggregationTolerance &&
                             std::abs(histogram.bins.back().mean_mpa - record.mean_mpa) <=
                                 kAggregationTolerance;
        if (!sameBin) {
            CycleBin bin;
            bin.range_mpa = record.range_mpa;
            bin.mean_mpa = record.mean_mpa;
            histogram.bins.push_back(bin);
        }
        auto& bin = histogram.bins.back();
        bin.cycles += record.weight;
        if (record.full_cycle) {
            ++bin.full_cycles;
            ++histogram.full_cycle_count;
        } else {
            ++bin.half_cycles;
            ++histogram.half_cycle_count;
        }
        histogram.total_cycles += record.weight;
    }
    if (!histogram.records.empty()) {
        histogram.residual_range_mpa =
            std::max_element(histogram.records.begin(), histogram.records.end(),
                             [](const CycleRecord& a, const CycleRecord& b) {
                                 return a.range_mpa < b.range_mpa;
                             })
                ->range_mpa;
    }
    return histogram;
}

RainflowCounter::RainflowCounter(RainflowConvention convention) : convention_(convention) {}

Result<CycleHistogram> RainflowCounter::countReversals(
    std::span<const double> reversals) const {
    if (reversals.empty()) {
        return ok(buildHistogram({}, convention_, 0));
    }
    for (double value : reversals) {
        if (!std::isfinite(value)) {
            return fail<CycleHistogram>(ErrorCode::NumericalError,
                                        "Non-finite reversal value in rainflow input");
        }
    }
    if (convention_ == RainflowConvention::ConsecutiveHalfCycles) {
        return countConsecutiveHalfCycles(reversals);
    }
    return countThesisFourPoint(reversals);
}

Result<CycleHistogram> RainflowCounter::countThesisFourPoint(
    std::span<const double> reversals) const {
    std::vector<double> stack;
    stack.reserve(reversals.size());
    std::vector<CycleRecord> records;

    for (double x : reversals) {
        stack.push_back(x);
        while (stack.size() >= 4) {
            const std::size_t m = stack.size();
            const double x0 = stack[m - 4];
            const double x1 = stack[m - 3];
            const double x2 = stack[m - 2];
            const double x3 = stack[m - 1];
            const double firstRange = rangeOf(x0, x1);
            const double middleRange = rangeOf(x1, x2);
            const double lastRange = rangeOf(x2, x3);
            if (middleRange <= firstRange && middleRange <= lastRange) {
                const double mean = 0.5 * (x1 + x2);
                addRecord(records, middleRange, mean, 1.0, true);
                // Remove the two middle reversals x1 and x2, leaving x0 adjacent to x3.
                stack.erase(stack.end() - 3);
                stack.erase(stack.end() - 2);
                // Re-examine the new top of the stack (a cycle may now span the removal point).
            } else {
                break;
            }
        }
    }

    for (std::size_t i = 0; i + 1 < stack.size(); ++i) {
        const double range = rangeOf(stack[i], stack[i + 1]);
        const double mean = 0.5 * (stack[i] + stack[i + 1]);
        addRecord(records, range, mean, 0.5, false);
    }

    return ok(buildHistogram(std::move(records), convention_, reversals.size()));
}

Result<CycleHistogram> RainflowCounter::countConsecutiveHalfCycles(
    std::span<const double> reversals) const {
    std::vector<CycleRecord> records;
    records.reserve(reversals.size());
    for (std::size_t i = 0; i + 1 < reversals.size(); ++i) {
        addRecord(records, rangeOf(reversals[i], reversals[i + 1]),
                  0.5 * (reversals[i] + reversals[i + 1]), 0.5, false);
    }
    return ok(buildHistogram(std::move(records), convention_, reversals.size()));
}

Result<CycleHistogram> RainflowCounter::countSamples(
    std::span<const double> stress_samples) const {
    auto reversals = reversalsFromSamples(stress_samples);
    if (!reversals) return reversals.error();
    return countReversals(reversals.value());
}

Result<std::vector<double>> RainflowCounter::reversalsFromSamples(
    std::span<const double> stress_samples) {
    return extractReversals(std::vector<double>(stress_samples.begin(), stress_samples.end()));
}

} // namespace hsa
