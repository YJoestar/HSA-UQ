#include "hsa/verification.hpp"

#include "hsa/damage.hpp"
#include "hsa/extrapolation.hpp"
#include "hsa/rainflow.hpp"
#include "hsa/sn_curve.hpp"
#include "hsa/thickness.hpp"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>

namespace hsa {
namespace {

std::string number(double value, int precision = 15) {
    std::ostringstream out;
    out << std::setprecision(precision) << value;
    return out.str();
}

VerificationCase makeCase(const std::string& id, const std::string& name,
                          const std::string& category) {
    VerificationCase item;
    item.id = id;
    item.name = name;
    item.category = category;
    return item;
}

void finalize(VerificationCase& item) {
    if (item.status == VerificationStatus::Passed || item.status == VerificationStatus::Failed) {
        return;
    }
    item.status = VerificationStatus::NotRun;
}

} // namespace

std::string BenchmarkRunner::statusName(VerificationStatus status) {
    switch (status) {
    case VerificationStatus::Passed: return "PASS";
    case VerificationStatus::Failed: return "FAIL";
    case VerificationStatus::NotRun: return "NOT RUN";
    case VerificationStatus::Unavailable: return "UNAVAILABLE";
    }
    return "NOT RUN";
}

VerificationReport BenchmarkRunner::runCoreVerification() {
    VerificationReport report;

    {
        auto item = makeCase("AV1", "Linear extrapolation reproduces a linear field",
                             "Analytical");
        LinearExtrapolation linear;
        const double a = 12.5;
        const double b = 30.0;
        std::vector<ReferencePoint> points{{0.4, a + b * 0.4}, {1.0, a + b * 1.0}};
        auto result = linear.extrapolate(points);
        item.expected = number(a);
        if (!result) {
            item.status = VerificationStatus::Failed;
            item.actual = result.error().toString();
        } else {
            item.actual = number(result.value().hot_spot_stress_mpa);
            item.status = std::abs(result.value().hot_spot_stress_mpa - a) <=
                                  1e-12 * std::max(1.0, std::abs(a))
                              ? VerificationStatus::Passed
                              : VerificationStatus::Failed;
        }
        item.tolerance = "abs <= 1e-12 * max(1, |a|)";
        report.cases.push_back(item);
    }

    {
        auto item = makeCase("AV2", "Quadratic extrapolation reproduces a quadratic field",
                             "Analytical");
        QuadraticExtrapolation quadratic;
        const double a = -7.25;
        const double b = 18.0;
        const double c = 9.0;
        auto field = [&](double x) { return a + b * x + c * x * x; };
        std::vector<ReferencePoint> points{
            {0.4, field(0.4)}, {0.9, field(0.9)}, {1.4, field(1.4)}};
        auto result = quadratic.extrapolate(points);
        item.expected = number(a);
        if (!result) {
            item.status = VerificationStatus::Failed;
            item.actual = result.error().toString();
        } else {
            item.actual = number(result.value().hot_spot_stress_mpa);
            item.status = std::abs(result.value().hot_spot_stress_mpa - a) <=
                                  1e-12 * std::max(1.0, std::abs(a))
                              ? VerificationStatus::Passed
                              : VerificationStatus::Failed;
        }
        item.tolerance = "abs <= 1e-12 * max(1, |a|)";
        report.cases.push_back(item);
    }

    {
        auto item = makeCase("AV3", "IIW linear weights sum to one", "Analytical");
        LinearExtrapolation linear;
        auto weights = linear.computeWeights({0.4, 1.0});
        item.expected = "1.0";
        if (!weights) {
            item.status = VerificationStatus::Failed;
            item.actual = weights.error().toString();
        } else {
            item.actual = number(weights.value().sum());
            item.status = std::abs(weights.value().sum() - 1.0) <= 1e-12
                              ? VerificationStatus::Passed
                              : VerificationStatus::Failed;
        }
        item.tolerance = "abs <= 1e-12";
        report.cases.push_back(item);
    }

    {
        auto item = makeCase("AV4", "IIW quadratic weights sum to one", "Analytical");
        QuadraticExtrapolation quadratic;
        auto weights = quadratic.computeWeights({0.4, 0.9, 1.4});
        item.expected = "1.0";
        if (!weights) {
            item.status = VerificationStatus::Failed;
            item.actual = weights.error().toString();
        } else {
            item.actual = number(weights.value().sum());
            item.status = std::abs(weights.value().sum() - 1.0) <= 1e-12
                              ? VerificationStatus::Passed
                              : VerificationStatus::Failed;
        }
        item.tolerance = "abs <= 1e-12";
        report.cases.push_back(item);
    }

    {
        auto item = makeCase("AV5", "Rainflow reproduces the Appendix A worked example",
                             "Analytical");
        RainflowCounter counter;
        const std::vector<double> reversals{0.0, 5.0, -3.0, 4.0, -3.0, 6.0, 0.0};
        auto histogram = counter.countReversals(reversals);
        item.expected = "full cycle range 7 mean 0.5 weight 1; half-cycles r=5,8,9,6 weight 0.5";
        if (!histogram) {
            item.status = VerificationStatus::Failed;
            item.actual = histogram.error().toString();
        } else {
            const auto& h = histogram.value();
            bool foundFull = false;
            for (const auto& bin : h.bins) {
                if (std::abs(bin.range_mpa - 7.0) < 1e-12 &&
                    std::abs(bin.mean_mpa - 0.5) < 1e-12 && bin.full_cycles == 1) {
                    foundFull = true;
                }
            }
            bool foundHalf = true;
            for (double range : {5.0, 8.0, 9.0, 6.0}) {
                bool found = false;
                for (const auto& bin : h.bins) {
                    if (std::abs(bin.range_mpa - range) < 1e-12 && bin.half_cycles == 1) {
                        found = true;
                    }
                }
                foundHalf = foundHalf && found;
            }
            item.actual = "full=" + std::string(foundFull ? "yes" : "no") +
                          ", half-cycles=" + std::string(foundHalf ? "yes" : "no") +
                          ", total weight=" + number(h.total_cycles);
            item.status = (foundFull && foundHalf &&
                           std::abs(h.total_cycles - 3.0) < 1e-12)
                              ? VerificationStatus::Passed
                              : VerificationStatus::Failed;
        }
        item.tolerance = "exact histogram and total weight 3.0";
        report.cases.push_back(item);
    }

    auto snParameters = SNParameters::create(90.0, 3.0, 5.0, 1.0e7, 1.0e8,
                                             FatigueConvention::VariableAmplitude);
    SNCurve curve(snParameters.value());

    {
        auto item = makeCase("AV6", "S-N curve yields N = 2e6 at FAT", "Analytical");
        const auto life = curve.evaluate(90.0);
        item.expected = "2000000";
        item.actual = number(life.cycles_to_failure);
        item.status = life.contributes && std::abs(life.cycles_to_failure - 2.0e6) <= 1.0
                          ? VerificationStatus::Passed
                          : VerificationStatus::Failed;
        item.tolerance = "abs <= 1 cycle";
        report.cases.push_back(item);
    }

    {
        auto item = makeCase("AV7", "S-N curve is continuous at the knee", "Analytical");
        const double knee = curve.kneeStressMpa();
        const auto primary = curve.evaluate(knee * (1.0 + 1e-12));
        const auto secondary = curve.evaluate(knee * (1.0 - 1e-12));
        const double relative =
            std::abs(primary.cycles_to_failure - secondary.cycles_to_failure) /
            primary.cycles_to_failure;
        item.expected = "relative difference <= 1e-6";
        item.actual = "relative difference = " + number(relative) + ", N_knee = " +
                      number(primary.cycles_to_failure);
        item.status = relative <= 1e-6 ? VerificationStatus::Passed
                                       : VerificationStatus::Failed;
        item.tolerance = "relative <= 1e-6";
        report.cases.push_back(item);
    }

    {
        auto item = makeCase("AV8", "S-N curve reaches N_cut at the cut-off stress",
                             "Analytical");
        const double cutOff = curve.cutOffStressMpa();
        const auto life = curve.evaluate(cutOff);
        item.expected = number(1.0e8);
        item.actual = number(life.cycles_to_failure);
        item.status = life.contributes && std::abs(life.cycles_to_failure - 1.0e8) <= 1.0
                          ? VerificationStatus::Passed
                          : VerificationStatus::Failed;
        item.tolerance = "abs <= 1 cycle";
        report.cases.push_back(item);
    }

    {
        auto item = makeCase("AV9", "One-bin Miner damage satisfies D = n/N", "Analytical");
        CycleHistogram histogram;
        CycleBin bin;
        bin.range_mpa = 100.0;
        bin.mean_mpa = 0.0;
        bin.cycles = 10.0;
        bin.full_cycles = 10;
        histogram.bins.push_back(bin);
        histogram.total_cycles = 10.0;
        const auto life = curve.evaluate(100.0);
        MinerDamageCalculator calculator;
        const auto damage = calculator.compute(histogram, curve);
        const double expectedValue = 10.0 / life.cycles_to_failure;
        item.expected = number(expectedValue);
        item.actual = number(damage.total_damage);
        item.status = std::abs(damage.total_damage - expectedValue) <=
                              1e-15 * std::max(1.0, expectedValue)
                          ? VerificationStatus::Passed
                          : VerificationStatus::Failed;
        item.tolerance = "abs <= 1e-15 * max(1, D)";
        report.cases.push_back(item);
    }

    {
        auto item = makeCase("AV10", "Thickness correction is identity at t = t_ref",
                             "Analytical");
        ThicknessCorrection correction(25.0, 0.2);
        auto factor = correction.factor(25.0);
        item.expected = "1.0";
        if (!factor) {
            item.status = VerificationStatus::Failed;
            item.actual = factor.error().toString();
        } else {
            item.actual = number(factor.value());
            item.status = std::abs(factor.value() - 1.0) <= 1e-15
                              ? VerificationStatus::Passed
                              : VerificationStatus::Failed;
        }
        item.tolerance = "abs <= 1e-15";
        report.cases.push_back(item);
    }

    {
        auto item = makeCase("X1", "Rainflow handles constant and empty histories", "Robustness");
        RainflowCounter counter;
        auto constant = counter.countSamples(std::vector<double>(10, 42.0));
        auto single = counter.countReversals(std::vector<double>{42.0});
        auto empty = counter.countReversals(std::vector<double>{});
        bool okValue = constant && single && empty && constant.value().total_cycles == 0.0 &&
                       single.value().total_cycles == 0.0 && empty.value().total_cycles == 0.0;
        item.expected = "zero cycles and no error";
        item.actual = okValue ? "zero cycles" : "unexpected result";
        item.status = okValue ? VerificationStatus::Passed : VerificationStatus::Failed;
        item.tolerance = "exact";
        report.cases.push_back(item);
    }

    {
        auto item = makeCase("X2", "Thickness correction is applied only above t_ref",
                             "Robustness");
        ThicknessCorrection correction(25.0, 0.2);
        auto below = correction.factor(20.0);
        auto above = correction.factor(40.0);
        const bool okValue = below && above && std::abs(below.value() - 1.0) < 1e-15 &&
                             above.value() < 1.0;
        item.expected = "factor=1 for t=20 mm; factor<1 for t=40 mm";
        item.actual = "f(20)=" + number(below ? below.value() : 0.0) +
                      ", f(40)=" + number(above ? above.value() : 0.0);
        item.status = okValue ? VerificationStatus::Passed : VerificationStatus::Failed;
        item.tolerance = "exact";
        report.cases.push_back(item);
    }

    for (auto& item : report.cases) {
        finalize(item);
        if (item.status == VerificationStatus::Passed) ++report.passed;
        else if (item.status == VerificationStatus::Failed) ++report.failed;
        else ++report.notRun;
    }
    return report;
}

} // namespace hsa
