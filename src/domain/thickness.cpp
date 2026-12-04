#include "hsa/thickness.hpp"

#include <cmath>

namespace hsa {

ThicknessCorrection::ThicknessCorrection(double referenceThicknessMm, double exponent)
    : t_ref_mm_(referenceThicknessMm), n_t_(exponent) {}

bool ThicknessCorrection::appliesTo(double thickness_mm) const {
    return thickness_mm > t_ref_mm_;
}

Result<double> ThicknessCorrection::factor(double thickness_mm) const {
    if (!std::isfinite(thickness_mm) || thickness_mm <= 0.0) {
        return fail<double>(ErrorCode::ConfigurationError,
                            "Plate thickness must be finite and positive",
                            std::to_string(thickness_mm));
    }
    if (!std::isfinite(t_ref_mm_) || t_ref_mm_ <= 0.0) {
        return fail<double>(ErrorCode::ConfigurationError, "Reference thickness is invalid");
    }
    if (!std::isfinite(n_t_) || n_t_ < 0.0) {
        return fail<double>(ErrorCode::ConfigurationError, "Thickness exponent is invalid");
    }
    if (!appliesTo(thickness_mm)) return ok(1.0);
    return ok(std::pow(t_ref_mm_ / thickness_mm, n_t_));
}

Result<double> ThicknessCorrection::correctStress(double stress_mpa, double thickness_mm) const {
    auto f = factor(thickness_mm);
    if (!f) return f.error();
    return ok(stress_mpa * f.value());
}

Result<void> ThicknessCorrection::validate(double thickness_mm) const {
    auto f = factor(thickness_mm);
    if (!f) return f.error();
    return success();
}

} // namespace hsa
