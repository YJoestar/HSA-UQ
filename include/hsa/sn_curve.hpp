#pragma once

#include "hsa/result.hpp"

#include <optional>
#include <string>

namespace hsa {

enum class FatigueConvention { ConstantAmplitude, VariableAmplitude };

[[nodiscard]] std::string toString(FatigueConvention convention);
[[nodiscard]] Result<FatigueConvention> parseFatigueConvention(const std::string& value);

struct SNParameters {
    double fatigue_class_mpa{90.0};
    double m1{3.0};
    double m2{5.0};
    double n_c{2.0e6};
    double n_knee{1.0e7};
    double n_cut{1.0e8};
    FatigueConvention convention{FatigueConvention::VariableAmplitude};

    [[nodiscard]] static Result<SNParameters> create(double fatigueClass, double m1, double m2,
                                                     double nKnee, double nCut,
                                                     FatigueConvention convention,
                                                     double nC = 2.0e6);
    [[nodiscard]] Result<void> validate() const;
};

enum class SNBranch { None, Primary, Secondary };

struct SNLife {
    bool contributes{false};
    double cycles_to_failure{0.0};
    double damage_per_cycle{0.0};
    SNBranch branch{SNBranch::None};
    std::string branchName;
};

class SNCurve {
public:
    explicit SNCurve(SNParameters parameters);

    [[nodiscard]] const SNParameters& parameters() const { return parameters_; }
    [[nodiscard]] double c1() const { return c1_; }
    [[nodiscard]] double c2() const { return c2_; }
    [[nodiscard]] double kneeStressMpa() const { return sigma_d_; }
    [[nodiscard]] double cutOffStressMpa() const { return sigma_l_; }
    [[nodiscard]] SNLife evaluate(double stress_range_mpa) const;

private:
    SNParameters parameters_;
    double c1_{0.0};
    double c2_{0.0};
    double sigma_d_{0.0};
    double sigma_l_{0.0};
};

} // namespace hsa
