#pragma once

#include "hsa/result.hpp"

#include <memory>
#include <string>
#include <vector>

namespace hsa {

struct ReferencePoint {
    double ratio_to_thickness{0.0};
    double stress_mpa{0.0};
};

struct ExtrapolationWeights {
    std::string method;
    std::vector<double> ratios;
    std::vector<double> weights;
    std::vector<std::string> exact_rational;
    std::vector<double> normative_display;
    bool nominal_configuration{false};

    [[nodiscard]] double sum() const;
};

struct ExtrapolationResult {
    double hot_spot_stress_mpa{0.0};
    double slope_mpa_per_ratio{0.0};
    std::string method;
    std::vector<ReferencePoint> reference_points;
    ExtrapolationWeights applied_weights;
};

class ExtrapolationStrategy {
public:
    virtual ~ExtrapolationStrategy() = default;

    [[nodiscard]] virtual std::string id() const = 0;
    [[nodiscard]] virtual std::string displayName() const = 0;
    [[nodiscard]] virtual std::vector<double> nominalRatios() const = 0;
    [[nodiscard]] virtual std::size_t requiredPointCount() const = 0;

    [[nodiscard]] virtual Result<ExtrapolationWeights> computeWeights(
        const std::vector<double>& ratios) const = 0;

    [[nodiscard]] Result<ExtrapolationResult> extrapolate(
        const std::vector<ReferencePoint>& points) const;
};

class LinearExtrapolation final : public ExtrapolationStrategy {
public:
    [[nodiscard]] std::string id() const override { return "linear_iiw"; }
    [[nodiscard]] std::string displayName() const override { return "IIW linear extrapolation"; }
    [[nodiscard]] std::vector<double> nominalRatios() const override { return {0.4, 1.0}; }
    [[nodiscard]] std::size_t requiredPointCount() const override { return 2; }
    [[nodiscard]] Result<ExtrapolationWeights> computeWeights(
        const std::vector<double>& ratios) const override;
};

class QuadraticExtrapolation final : public ExtrapolationStrategy {
public:
    [[nodiscard]] std::string id() const override { return "quadratic_iiw"; }
    [[nodiscard]] std::string displayName() const override { return "IIW quadratic extrapolation"; }
    [[nodiscard]] std::vector<double> nominalRatios() const override { return {0.4, 0.9, 1.4}; }
    [[nodiscard]] std::size_t requiredPointCount() const override { return 3; }
    [[nodiscard]] Result<ExtrapolationWeights> computeWeights(
        const std::vector<double>& ratios) const override;
};

[[nodiscard]] Result<std::unique_ptr<ExtrapolationStrategy>> makeExtrapolationStrategy(
    const std::string& method);

[[nodiscard]] bool isKnownExtrapolationMethod(const std::string& method);

} // namespace hsa
