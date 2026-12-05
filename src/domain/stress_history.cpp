#include "hsa/stress_history.hpp"

#include <algorithm>
#include <cmath>

namespace hsa {

StressDataset::StressDataset(std::vector<double> time_s, std::vector<Column> columns,
                             std::string provenance_label)
    : time_(std::move(time_s)), columns_(std::move(columns)),
      provenance_label_(std::move(provenance_label)) {}

Result<StressDataset> StressDataset::create(std::vector<double> time_s,
                                            std::vector<Column> columns,
                                            std::string provenance_label) {
    if (time_s.empty()) {
        return fail<StressDataset>(ErrorCode::InputDataError, "Stress history is empty");
    }
    if (columns.empty()) {
        return fail<StressDataset>(ErrorCode::InputDataError, "No stress columns were supplied");
    }
    for (std::size_t i = 0; i < time_s.size(); ++i) {
        if (!std::isfinite(time_s[i])) {
            return fail<StressDataset>(ErrorCode::InputDataError, "Non-finite timestamp",
                                       "row " + std::to_string(i + 2));
        }
        if (i > 0 && !(time_s[i] > time_s[i - 1])) {
            return fail<StressDataset>(ErrorCode::InputDataError,
                                       "Timestamps must be strictly increasing",
                                       "row " + std::to_string(i + 2));
        }
    }
    std::vector<std::string> names;
    for (auto& column : columns) {
        if (column.name.empty()) {
            return fail<StressDataset>(ErrorCode::InputDataError, "Stress column has no name");
        }
        if (std::find(names.begin(), names.end(), column.name) != names.end()) {
            return fail<StressDataset>(ErrorCode::InputDataError,
                                       "Duplicate stress column mapping", column.name);
        }
        names.push_back(column.name);
        if (!std::isfinite(column.ratio_to_thickness) || column.ratio_to_thickness <= 0.0) {
            return fail<StressDataset>(ErrorCode::InputDataError,
                                       "Reference distance ratio must be positive", column.name);
        }
        if (column.values_mpa.size() != time_s.size()) {
            return fail<StressDataset>(ErrorCode::InputDataError,
                                       "Stress column length does not match time column",
                                       column.name);
        }
        for (std::size_t i = 0; i < column.values_mpa.size(); ++i) {
            if (!std::isfinite(column.values_mpa[i])) {
                return fail<StressDataset>(ErrorCode::NumericalError, "Non-finite stress value",
                                           column.name + ", row " + std::to_string(i + 2));
            }
        }
    }
    std::sort(columns.begin(), columns.end(), [](const Column& a, const Column& b) {
        return a.ratio_to_thickness < b.ratio_to_thickness;
    });
    for (std::size_t i = 1; i < columns.size(); ++i) {
        if (std::abs(columns[i].ratio_to_thickness - columns[i - 1].ratio_to_thickness) < 1e-12) {
            return fail<StressDataset>(ErrorCode::InputDataError,
                                       "Duplicate reference distance mapping");
        }
    }
    return ok(StressDataset(std::move(time_s), std::move(columns), std::move(provenance_label)));
}

const StressDataset::Column* StressDataset::findColumn(const std::string& name) const {
    auto it = std::find_if(columns_.begin(), columns_.end(),
                           [&](const Column& c) { return c.name == name; });
    return it == columns_.end() ? nullptr : &(*it);
}

std::vector<double> StressDataset::ratios() const {
    std::vector<double> result;
    result.reserve(columns_.size());
    for (const auto& column : columns_) result.push_back(column.ratio_to_thickness);
    return result;
}

Result<std::vector<double>> StressDataset::sampleAtRatio(double ratio) const {
    if (!std::isfinite(ratio) || ratio <= 0.0) {
        return fail<std::vector<double>>(ErrorCode::ConfigurationError,
                                         "Invalid reference distance ratio",
                                         std::to_string(ratio));
    }
    if (columns_.empty()) {
        return fail<std::vector<double>>(ErrorCode::InputDataError, "Dataset has no columns");
    }
    if (ratio < columns_.front().ratio_to_thickness - 1e-12 ||
        ratio > columns_.back().ratio_to_thickness + 1e-12) {
        return fail<std::vector<double>>(
            ErrorCode::ConfigurationError, "Reference distance lies outside the sampled range",
            "requested x/t = " + std::to_string(ratio) + ", available [" +
                std::to_string(columns_.front().ratio_to_thickness) + ", " +
                std::to_string(columns_.back().ratio_to_thickness) + "]");
    }

    for (const auto& column : columns_) {
        if (std::abs(column.ratio_to_thickness - ratio) < 1e-12) {
            return ok(column.values_mpa);
        }
    }

    std::size_t upper = 1;
    while (upper < columns_.size() && columns_[upper].ratio_to_thickness < ratio - 1e-12) {
        ++upper;
    }
    if (upper >= columns_.size()) upper = columns_.size() - 1;
    const auto& lowerColumn = columns_[upper - 1];
    const auto& upperColumn = columns_[upper];
    const double span = upperColumn.ratio_to_thickness - lowerColumn.ratio_to_thickness;
    const double t = (ratio - lowerColumn.ratio_to_thickness) / span;

    std::vector<double> values(sampleCount());
    for (std::size_t i = 0; i < values.size(); ++i) {
        values[i] = (1.0 - t) * lowerColumn.values_mpa[i] + t * upperColumn.values_mpa[i];
    }
    return ok(std::move(values));
}

Result<void> StressDataset::addWeightedSamplesAtRatio(
    double ratio, double weight, std::span<double> output) const {
    if (!std::isfinite(ratio) || ratio <= 0.0) {
        return fail<void>(ErrorCode::ConfigurationError,
                          "Invalid reference distance ratio",
                          std::to_string(ratio));
    }
    if (output.size() != time_.size()) {
        return fail<void>(ErrorCode::NumericalError,
                          "Output length does not match stress history");
    }
    if (columns_.empty()) {
        return fail<void>(ErrorCode::InputDataError, "Dataset has no columns");
    }
    if (ratio < columns_.front().ratio_to_thickness - 1e-12 ||
        ratio > columns_.back().ratio_to_thickness + 1e-12) {
        return fail<void>(
            ErrorCode::ConfigurationError,
            "Reference distance lies outside the sampled range",
            "requested x/t = " + std::to_string(ratio) + ", available [" +
                std::to_string(columns_.front().ratio_to_thickness) + ", " +
                std::to_string(columns_.back().ratio_to_thickness) + "]");
    }

    const auto exact = std::find_if(
        columns_.begin(), columns_.end(),
        [ratio](const Column& column) {
            return std::abs(column.ratio_to_thickness - ratio) < 1e-12;
        });
    if (exact != columns_.end()) {
        for (std::size_t i = 0; i < output.size(); ++i) {
            output[i] += weight * exact->values_mpa[i];
        }
        return ok();
    }

    const auto upper = std::upper_bound(
        columns_.begin(), columns_.end(), ratio,
        [](double value, const Column& column) {
            return value < column.ratio_to_thickness - 1e-12;
        });
    if (upper == columns_.begin()) {
        return fail<void>(ErrorCode::ConfigurationError,
                          "Reference distance lies outside the sampled range");
    }
    const auto lower = upper - 1;
    if (upper == columns_.end()) {
        const auto& values = lower->values_mpa;
        for (std::size_t i = 0; i < output.size(); ++i) {
            output[i] += weight * values[i];
        }
        return ok();
    }

    const double span = upper->ratio_to_thickness - lower->ratio_to_thickness;
    const double t = (ratio - lower->ratio_to_thickness) / span;
    const double lowerWeight = weight * (1.0 - t);
    const double upperWeight = weight * t;
    for (std::size_t i = 0; i < output.size(); ++i) {
        output[i] += lowerWeight * lower->values_mpa[i] +
                     upperWeight * upper->values_mpa[i];
    }
    return ok();
}

StressSample StressDataset::sample(std::size_t index) const {
    StressSample out;
    out.time_s = time_[index];
    out.values_mpa.reserve(columns_.size());
    for (const auto& column : columns_) out.values_mpa.push_back(column.values_mpa[index]);
    return out;
}

Result<std::vector<double>> extractReversals(const std::vector<double>& samples,
                                             double tolerance) {
    return extractReversals(std::span<const double>(samples), tolerance);
}

Result<std::vector<double>> extractReversals(std::span<const double> samples,
                                             double tolerance) {
    if (samples.empty()) {
        return ok(std::vector<double>{});
    }
    for (double value : samples) {
        if (!std::isfinite(value)) {
            return fail<std::vector<double>>(ErrorCode::NumericalError,
                                             "Non-finite stress value in history");
        }
    }

    std::vector<double> compressed;
    compressed.reserve(samples.size());
    compressed.push_back(samples.front());
    for (std::size_t i = 1; i < samples.size(); ++i) {
        if (std::abs(samples[i] - compressed.back()) > tolerance) {
            compressed.push_back(samples[i]);
        }
    }
    if (compressed.size() <= 2) return ok(compressed);

    std::vector<double> reversals;
    reversals.reserve(compressed.size());
    reversals.push_back(compressed.front());
    for (std::size_t i = 1; i + 1 < compressed.size(); ++i) {
        const double previous = compressed[i - 1];
        const double current = compressed[i];
        const double next = compressed[i + 1];
        const bool isPeak = current > previous && current >= next;
        const bool isValley = current < previous && current <= next;
        if (isPeak || isValley) reversals.push_back(current);
    }
    if (std::abs(compressed.back() - reversals.back()) > tolerance) {
        reversals.push_back(compressed.back());
    }
    return ok(std::move(reversals));
}

} // namespace hsa
