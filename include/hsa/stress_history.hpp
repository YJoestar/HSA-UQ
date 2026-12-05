#pragma once

#include "hsa/result.hpp"

#include <cstddef>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace hsa {

struct StressSample {
    double time_s{0.0};
    std::vector<double> values_mpa;
};

class StressDataset {
public:
    struct Column {
        std::string name;
        double ratio_to_thickness{0.0};
        std::vector<double> values_mpa;
    };

    StressDataset() = default;
    StressDataset(std::vector<double> time_s, std::vector<Column> columns,
                  std::string provenance_label);

    [[nodiscard]] static Result<StressDataset> create(std::vector<double> time_s,
                                                      std::vector<Column> columns,
                                                      std::string provenance_label = {});

    [[nodiscard]] std::size_t sampleCount() const { return time_.size(); }
    [[nodiscard]] std::size_t columnCount() const { return columns_.size(); }
    [[nodiscard]] bool empty() const { return time_.empty(); }
    [[nodiscard]] const std::vector<double>& time() const { return time_; }
    [[nodiscard]] const std::vector<Column>& columns() const { return columns_; }
    [[nodiscard]] const std::string& provenanceLabel() const { return provenance_label_; }

    [[nodiscard]] const Column* findColumn(const std::string& name) const;
    [[nodiscard]] std::vector<double> ratios() const;

    [[nodiscard]] Result<std::vector<double>> sampleAtRatio(double ratio) const;

    [[nodiscard]] Result<void> addWeightedSamplesAtRatio(
        double ratio, double weight, std::span<double> output) const;

    [[nodiscard]] StressSample sample(std::size_t index) const;

private:
    std::vector<double> time_;
    std::vector<Column> columns_;
    std::string provenance_label_;
};

[[nodiscard]] Result<std::vector<double>> extractReversals(const std::vector<double>& samples,
                                                           double tolerance = 1e-12);
[[nodiscard]] Result<std::vector<double>> extractReversals(std::span<const double> samples,
                                                           double tolerance = 1e-12);

} // namespace hsa
