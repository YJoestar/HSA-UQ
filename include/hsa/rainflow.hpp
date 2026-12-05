#pragma once

#include "hsa/result.hpp"
#include "hsa/stress_history.hpp"

#include <cstdint>
#include <span>
#include <string>
#include <vector>

namespace hsa {

enum class RainflowConvention {
    ThesisFourPoint,
    ConsecutiveHalfCycles
};

[[nodiscard]] std::string toString(RainflowConvention convention);
[[nodiscard]] Result<RainflowConvention> parseRainflowConvention(const std::string& value);

struct CycleRecord {
    double range_mpa{0.0};
    double mean_mpa{0.0};
    double weight{0.0};
    bool full_cycle{true};
};

struct CycleBin {
    double range_mpa{0.0};
    double mean_mpa{0.0};
    double cycles{0.0};
    std::uint64_t full_cycles{0};
    std::uint64_t half_cycles{0};
};

struct CycleHistogram {
    std::vector<CycleBin> bins;
    std::vector<CycleRecord> records;
    double total_cycles{0.0};
    double residual_range_mpa{0.0};
    std::uint64_t full_cycle_count{0};
    std::uint64_t half_cycle_count{0};
    std::size_t reversal_count{0};
    RainflowConvention convention{RainflowConvention::ThesisFourPoint};
};

class RainflowCounter {
public:
    explicit RainflowCounter(RainflowConvention convention = RainflowConvention::ThesisFourPoint);

    [[nodiscard]] RainflowConvention convention() const { return convention_; }

    [[nodiscard]] Result<CycleHistogram> countReversals(
        std::span<const double> reversals) const;

    [[nodiscard]] Result<CycleHistogram> countSamples(
        std::span<const double> stress_samples) const;

    [[nodiscard]] static Result<std::vector<double>> reversalsFromSamples(
        std::span<const double> stress_samples);

private:
    [[nodiscard]] Result<CycleHistogram> countThesisFourPoint(
        std::span<const double> reversals) const;
    [[nodiscard]] Result<CycleHistogram> countConsecutiveHalfCycles(
        std::span<const double> reversals) const;

    RainflowConvention convention_;
};

[[nodiscard]] CycleHistogram buildHistogram(std::vector<CycleRecord> records,
                                           RainflowConvention convention,
                                           std::size_t reversalCount);

} // namespace hsa
