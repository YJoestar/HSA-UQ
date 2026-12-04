#pragma once

#include "hsa/result.hpp"

namespace hsa {

class ThicknessCorrection {
public:
    ThicknessCorrection() = default;
    ThicknessCorrection(double referenceThicknessMm, double exponent);

    [[nodiscard]] double referenceThicknessMm() const { return t_ref_mm_; }
    [[nodiscard]] double exponent() const { return n_t_; }

    [[nodiscard]] bool appliesTo(double thickness_mm) const;
    [[nodiscard]] Result<double> factor(double thickness_mm) const;
    [[nodiscard]] Result<double> correctStress(double stress_mpa, double thickness_mm) const;
    [[nodiscard]] Result<void> validate(double thickness_mm) const;

private:
    double t_ref_mm_{25.0};
    double n_t_{0.2};
};

} // namespace hsa
