#include "hsa/extrapolation.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <numeric>

namespace hsa {
namespace {

constexpr double kRatioTolerance = 1e-12;

bool nearlyEqual(double a, double b) {
    return std::abs(a - b) <= 1e-12 * std::max({1.0, std::abs(a), std::abs(b)});
}

Result<void> validateRatios(const std::vector<double>& ratios, std::size_t expected) {
    if (ratios.size() != expected) {
        return fail<void>(ErrorCode::ConfigurationError,
                          "Unexpected number of reference distances",
                          "expected " + std::to_string(expected) + ", got " +
                              std::to_string(ratios.size()));
    }
    for (double ratio : ratios) {
        if (!std::isfinite(ratio) || ratio <= 0.0) {
            return fail<void>(ErrorCode::ConfigurationError,
                              "Reference distance ratio must be finite and positive",
                              std::to_string(ratio));
        }
    }
    for (std::size_t i = 1; i < ratios.size(); ++i) {
        if (!(ratios[i] > ratios[i - 1])) {
            return fail<void>(ErrorCode::ConfigurationError,
                              "Reference distances must be strictly increasing",
                              "ratio index " + std::to_string(i));
        }
    }
    return success();
}

Result<ExtrapolationWeights> computeLagrangeWeights(const std::string& method,
                                                    const std::vector<double>& ratios,
                                                    const std::vector<std::string>& exact,
                                                    const std::vector<double>& display,
                                                    const std::vector<double>& nominal) {
    auto valid = validateRatios(ratios, nominal.size());
    if (!valid) return valid.error();

    bool nominalConfiguration = true;
    for (std::size_t i = 0; i < ratios.size(); ++i) {
        nominalConfiguration = nominalConfiguration && nearlyEqual(ratios[i], nominal[i]);
    }

    ExtrapolationWeights out;
    out.method = method;
    out.ratios = ratios;
    out.weights.resize(ratios.size(), 0.0);
    out.nominal_configuration = nominalConfiguration;

    if (nominalConfiguration) {
        out.weights = {exact.size() == 2 ? 5.0 / 3.0 : 63.0 / 25.0,
                       exact.size() == 2 ? -2.0 / 3.0 : -56.0 / 25.0};
        if (exact.size() == 3) out.weights.push_back(18.0 / 25.0);
        out.exact_rational = exact;
        out.normative_display = display;
    } else {
        for (std::size_t i = 0; i < ratios.size(); ++i) {
            double value = 1.0;
            for (std::size_t j = 0; j < ratios.size(); ++j) {
                if (i == j) continue;
                value *= (0.0 - ratios[j]) / (ratios[i] - ratios[j]);
            }
            out.weights[i] = value;
        }
        out.exact_rational.assign(ratios.size(), "computed_lagrange");
        out.normative_display.clear();
    }

    const double total = out.sum();
    if (!std::isfinite(total) || std::abs(total - 1.0) > kRatioTolerance) {
        return fail<ExtrapolationWeights>(ErrorCode::ConfigurationError,
                                          "Extrapolation weights do not sum to one",
                                          "sum = " + std::to_string(total));
    }
    return ok(std::move(out));
}

} // namespace

double ExtrapolationWeights::sum() const {
    return std::accumulate(weights.begin(), weights.end(), 0.0);
}

Result<ExtrapolationWeights> LinearExtrapolation::computeWeights(
    const std::vector<double>& ratios) const {
    return computeLagrangeWeights(id(), ratios, {"5/3", "-2/3"}, {1.67, -0.67}, nominalRatios());
}

Result<ExtrapolationWeights> QuadraticExtrapolation::computeWeights(
    const std::vector<double>& ratios) const {
    return computeLagrangeWeights(id(), ratios, {"63/25", "-56/25", "18/25"},
                                  {2.5, -2.2, 0.7}, nominalRatios());
}

Result<ExtrapolationResult> ExtrapolationStrategy::extrapolate(
    const std::vector<ReferencePoint>& points) const {
    if (points.size() != requiredPointCount()) {
        return fail<ExtrapolationResult>(
            ErrorCode::ConfigurationError, "Unexpected number of reference points",
            "expected " + std::to_string(requiredPointCount()) + ", got " +
                std::to_string(points.size()));
    }

    std::vector<double> ratios;
    ratios.reserve(points.size());
    for (const auto& point : points) {
        if (!std::isfinite(point.ratio_to_thickness) || !std::isfinite(point.stress_mpa)) {
            return fail<ExtrapolationResult>(ErrorCode::NumericalError,
                                             "Non-finite reference point value");
        }
        ratios.push_back(point.ratio_to_thickness);
    }

    auto weightsResult = computeWeights(ratios);
    if (!weightsResult) return weightsResult.error();
    const auto& weights = weightsResult.value();

    double hotSpot = 0.0;
    double slope = 0.0;
    for (std::size_t i = 0; i < points.size(); ++i) {
        hotSpot += weights.weights[i] * points[i].stress_mpa;
        double derivative = weights.weights[i];
        for (std::size_t j = 0; j < points.size(); ++j) {
            if (i == j) continue;
            derivative *= -1.0 / points[j].ratio_to_thickness;
        }
        slope += derivative * points[i].stress_mpa;
    }

    ExtrapolationResult result;
    result.hot_spot_stress_mpa = hotSpot;
    result.slope_mpa_per_ratio = slope;
    result.method = id();
    result.reference_points = points;
    result.applied_weights = weights;
    return ok(std::move(result));
}

bool isKnownExtrapolationMethod(const std::string& method) {
    return method == "linear_iiw" || method == "linear" ||
           method == "quadratic_iiw" || method == "quadratic";
}

Result<std::unique_ptr<ExtrapolationStrategy>> makeExtrapolationStrategy(
    const std::string& method) {
    if (method == "linear_iiw" || method == "linear") {
        return ok<std::unique_ptr<ExtrapolationStrategy>>(std::make_unique<LinearExtrapolation>());
    }
    if (method == "quadratic_iiw" || method == "quadratic") {
        return ok<std::unique_ptr<ExtrapolationStrategy>>(
            std::make_unique<QuadraticExtrapolation>());
    }
    return fail<std::unique_ptr<ExtrapolationStrategy>>(
        ErrorCode::ConfigurationError, "Unsupported extrapolation method", method);
}

} // namespace hsa
