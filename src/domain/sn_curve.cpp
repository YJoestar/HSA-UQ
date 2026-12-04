#include "hsa/sn_curve.hpp"

#include <cmath>
#include <stdexcept>

namespace hsa {

std::string toString(FatigueConvention convention) {
    return convention == FatigueConvention::ConstantAmplitude ? "CA" : "VA";
}

Result<FatigueConvention> parseFatigueConvention(const std::string& value) {
    if (value == "CA" || value == "ca" || value == "constant_amplitude") {
        return ok(FatigueConvention::ConstantAmplitude);
    }
    if (value == "VA" || value == "va" || value == "variable_amplitude") {
        return ok(FatigueConvention::VariableAmplitude);
    }
    return fail<FatigueConvention>(ErrorCode::ConfigurationError,
                                   "Unsupported fatigue convention", value);
}

Result<SNParameters> SNParameters::create(double fatigueClass, double m1, double m2,
                                          double nKnee, double nCut,
                                          FatigueConvention convention, double nC) {
    SNParameters p;
    p.fatigue_class_mpa = fatigueClass;
    p.m1 = m1;
    p.m2 = m2;
    p.n_c = nC;
    p.n_knee = nKnee;
    p.n_cut = nCut;
    p.convention = convention;
    auto valid = p.validate();
    if (!valid) return valid.error();
    return ok(p);
}

Result<void> SNParameters::validate() const {
    if (!std::isfinite(fatigue_class_mpa) || fatigue_class_mpa <= 0.0) {
        return fail<void>(ErrorCode::ConfigurationError, "FAT must be finite and positive");
    }
    if (!std::isfinite(m1) || m1 <= 1.0) {
        return fail<void>(ErrorCode::ConfigurationError, "Primary S-N slope m1 must exceed 1");
    }
    if (!std::isfinite(m2) || m2 <= m1) {
        return fail<void>(ErrorCode::ConfigurationError, "Secondary S-N slope m2 must exceed m1");
    }
    if (!std::isfinite(n_c) || n_c <= 0.0) {
        return fail<void>(ErrorCode::ConfigurationError, "Reference cycle count N_C must be positive");
    }
    if (!std::isfinite(n_knee) || n_knee <= n_c) {
        return fail<void>(ErrorCode::ConfigurationError, "N_knee must exceed N_C");
    }
    if (!std::isfinite(n_cut) || n_cut <= n_knee) {
        return fail<void>(ErrorCode::ConfigurationError, "N_cut must exceed N_knee");
    }
    return success();
}

SNCurve::SNCurve(SNParameters parameters) : parameters_(parameters) {
    const auto valid = parameters_.validate();
    if (!valid) throw std::invalid_argument(valid.error().toString());

    c1_ = std::pow(parameters_.fatigue_class_mpa, parameters_.m1) * parameters_.n_c;
    sigma_d_ = parameters_.fatigue_class_mpa *
               std::pow(parameters_.n_c / parameters_.n_knee, 1.0 / parameters_.m1);
    c2_ = std::pow(sigma_d_, parameters_.m2) * parameters_.n_knee;
    sigma_l_ = sigma_d_ * std::pow(parameters_.n_knee / parameters_.n_cut, 1.0 / parameters_.m2);
}

SNLife SNCurve::evaluate(double stress_range_mpa) const {
    SNLife life;
    if (!std::isfinite(stress_range_mpa) || stress_range_mpa <= 0.0) {
        life.branchName = "none";
        return life;
    }

    if (parameters_.convention == FatigueConvention::ConstantAmplitude) {
        if (stress_range_mpa < sigma_d_) {
            life.branchName = "below_CA_fatigue_limit";
            return life;
        }
        life.contributes = true;
        life.branch = SNBranch::Primary;
        life.branchName = "CA_primary";
        life.cycles_to_failure = c1_ * std::pow(stress_range_mpa, -parameters_.m1);
        life.damage_per_cycle = 1.0 / life.cycles_to_failure;
        return life;
    }

    if (stress_range_mpa >= sigma_d_) {
        life.contributes = true;
        life.branch = SNBranch::Primary;
        life.branchName = "VA_primary";
        life.cycles_to_failure = c1_ * std::pow(stress_range_mpa, -parameters_.m1);
        life.damage_per_cycle = 1.0 / life.cycles_to_failure;
        return life;
    }
    if (stress_range_mpa >= sigma_l_) {
        life.contributes = true;
        life.branch = SNBranch::Secondary;
        life.branchName = "VA_secondary";
        life.cycles_to_failure = c2_ * std::pow(stress_range_mpa, -parameters_.m2);
        life.damage_per_cycle = 1.0 / life.cycles_to_failure;
        return life;
    }
    life.branchName = "below_VA_cut_off";
    return life;
}

} // namespace hsa
