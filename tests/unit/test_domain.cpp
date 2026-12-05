#include "hsa/damage.hpp"
#include "hsa/extrapolation.hpp"
#include "hsa/pipeline.hpp"
#include "hsa/rainflow.hpp"
#include "hsa/robustness.hpp"
#include "hsa/sn_curve.hpp"
#include "hsa/stress_history.hpp"
#include "hsa/thickness.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

using namespace hsa;

namespace {

constexpr double kEps = 1e-12;

SNParameters validVaParameters() {
    auto result = SNParameters::create(90.0, 3.0, 5.0, 1.0e7, 1.0e8,
                                       FatigueConvention::VariableAmplitude);
    EXPECT_TRUE(result.hasValue());
    return result.value();
}

double quadraticField(double x, double a, double b, double c) {
    return a + b * x + c * x * x;
}

} // namespace

// ---------------------------------------------------------------------------
// AV1 - AV4: extrapolation
// ---------------------------------------------------------------------------
TEST(Extrapolation, LinearReproducesLinearField) {
    LinearExtrapolation linear;
    const double intercept = 12.5;
    const double slope = 30.0;
    std::vector<ReferencePoint> points{{0.4, intercept + slope * 0.4},
                                       {1.0, intercept + slope * 1.0}};
    auto result = linear.extrapolate(points);
    ASSERT_TRUE(result.hasValue());
    EXPECT_NEAR(result.value().hot_spot_stress_mpa, intercept, kEps);
}

TEST(Extrapolation, QuadraticReproducesQuadraticField) {
    QuadraticExtrapolation quadratic;
    const double a = -7.25;
    const double b = 18.0;
    const double c = 9.0;
    std::vector<ReferencePoint> points{{0.4, quadraticField(0.4, a, b, c)},
                                       {0.9, quadraticField(0.9, a, b, c)},
                                       {1.4, quadraticField(1.4, a, b, c)}};
    auto result = quadratic.extrapolate(points);
    ASSERT_TRUE(result.hasValue());
    EXPECT_NEAR(result.value().hot_spot_stress_mpa, a, 1e-10);
}

TEST(Extrapolation, LinearWeightsAreExactRationalsAndSumToOne) {
    LinearExtrapolation linear;
    auto weights = linear.computeWeights({0.4, 1.0});
    ASSERT_TRUE(weights.hasValue());
    EXPECT_DOUBLE_EQ(weights.value().weights[0], 5.0 / 3.0);
    EXPECT_DOUBLE_EQ(weights.value().weights[1], -2.0 / 3.0);
    EXPECT_NEAR(weights.value().sum(), 1.0, kEps);
}

TEST(Extrapolation, QuadraticWeightsAreExactRationalsAndSumToOne) {
    QuadraticExtrapolation quadratic;
    auto weights = quadratic.computeWeights({0.4, 0.9, 1.4});
    ASSERT_TRUE(weights.hasValue());
    EXPECT_DOUBLE_EQ(weights.value().weights[0], 63.0 / 25.0);
    EXPECT_DOUBLE_EQ(weights.value().weights[1], -56.0 / 25.0);
    EXPECT_DOUBLE_EQ(weights.value().weights[2], 18.0 / 25.0);
    EXPECT_NEAR(weights.value().sum(), 1.0, kEps);
}

TEST(Extrapolation, NonNominalDistancesRecomputeLagrangeWeights) {
    LinearExtrapolation linear;
    auto weights = linear.computeWeights({0.5, 1.2});
    ASSERT_TRUE(weights.hasValue());
    EXPECT_NEAR(weights.value().sum(), 1.0, kEps);
    EXPECT_FALSE(weights.value().nominal_configuration);
    // Linear extrapolation of f(x)=1+x to x=0 must return 1.
    std::vector<ReferencePoint> points{{0.5, 1.5}, {1.2, 2.2}};
    auto result = linear.extrapolate(points);
    ASSERT_TRUE(result.hasValue());
    EXPECT_NEAR(result.value().hot_spot_stress_mpa, 1.0, 1e-10);
}

TEST(Extrapolation, RejectsNonIncreasingOrNonPositiveDistances) {
    LinearExtrapolation linear;
    EXPECT_FALSE(linear.computeWeights({0.4}).hasValue());
    EXPECT_FALSE(linear.computeWeights({1.0, 0.4}).hasValue());
    EXPECT_FALSE(linear.computeWeights({-0.4, 1.0}).hasValue());
    EXPECT_FALSE(linear.computeWeights({0.4, 0.4}).hasValue());
}

TEST(Extrapolation, RejectsNonFiniteStress) {
    LinearExtrapolation linear;
    std::vector<ReferencePoint> points{{0.4, std::nan("")}, {1.0, 10.0}};
    EXPECT_FALSE(linear.extrapolate(points).hasValue());
}

// ---------------------------------------------------------------------------
// AV5: rainflow Appendix A
// ---------------------------------------------------------------------------
TEST(Rainflow, ReproducesAppendixAWorkedExample) {
    RainflowCounter counter;
    const std::vector<double> reversals{0.0, 5.0, -3.0, 4.0, -3.0, 6.0, 0.0};
    auto histogram = counter.countReversals(reversals);
    ASSERT_TRUE(histogram.hasValue());
    const auto& h = histogram.value();
    EXPECT_NEAR(h.total_cycles, 3.0, kEps);
    EXPECT_EQ(h.full_cycle_count, 1u);
    EXPECT_EQ(h.half_cycle_count, 4u);

    bool fullFound = false;
    for (const auto& bin : h.bins) {
        if (std::abs(bin.range_mpa - 7.0) < kEps && std::abs(bin.mean_mpa - 0.5) < kEps) {
            fullFound = true;
            EXPECT_NEAR(bin.cycles, 1.0, kEps);
            EXPECT_EQ(bin.full_cycles, 1u);
        }
    }
    EXPECT_TRUE(fullFound);

    for (double range : {5.0, 8.0, 9.0, 6.0}) {
        bool found = false;
        for (const auto& bin : h.bins) {
            if (std::abs(bin.range_mpa - range) < kEps) {
                found = true;
                EXPECT_NEAR(bin.cycles, 0.5, kEps);
                EXPECT_EQ(bin.half_cycles, 1u);
            }
        }
        EXPECT_TRUE(found) << "missing half-cycle range " << range;
    }
}

TEST(Rainflow, EmptyAndConstantHistoriesProduceNoCycles) {
    RainflowCounter counter;
    auto empty = counter.countReversals(std::vector<double>{});
    EXPECT_TRUE(empty.hasValue());
    EXPECT_DOUBLE_EQ(empty.value().total_cycles, 0.0);
    auto constant = counter.countSamples(std::vector<double>(20, 42.0));
    EXPECT_TRUE(constant.hasValue());
    EXPECT_DOUBLE_EQ(constant.value().total_cycles, 0.0);
}

TEST(Rainflow, EmptySamplesProduceNoCycles) {
    RainflowCounter counter;
    auto histogram = counter.countSamples(std::vector<double>{});
    ASSERT_TRUE(histogram.hasValue());
    EXPECT_DOUBLE_EQ(histogram.value().total_cycles, 0.0);
}

TEST(Rainflow, MonotonicHistoryBecomesOneHalfCycle) {
    RainflowCounter counter;
    auto histogram = counter.countSamples(std::vector<double>{0.0, 1.0, 2.0, 3.0});
    ASSERT_TRUE(histogram.hasValue());
    EXPECT_NEAR(histogram.value().total_cycles, 0.5, kEps);
    EXPECT_EQ(histogram.value().half_cycle_count, 1u);
    EXPECT_NEAR(histogram.value().bins.front().range_mpa, 3.0, kEps);
}

TEST(Rainflow, NegativeAndLargeRangesAreNonNegative) {
    RainflowCounter counter;
    const std::vector<double> reversals{-1000.0, 1000.0, -500.0, 500.0, -1000.0, 1000.0};
    auto histogram = counter.countReversals(reversals);
    ASSERT_TRUE(histogram.hasValue());
    for (const auto& bin : histogram.value().bins) {
        EXPECT_GE(bin.range_mpa, 0.0);
    }
}

TEST(Rainflow, PlateauSamplesAreCompressedBeforeCounting) {
    RainflowCounter counter;
    const std::vector<double> samples{0.0, 0.0, 5.0, 5.0, 5.0, -5.0, -5.0, 0.0, 0.0};
    auto histogram = counter.countSamples(samples);
    ASSERT_TRUE(histogram.hasValue());
    EXPECT_GT(histogram.value().total_cycles, 0.0);
    for (const auto& bin : histogram.value().bins) {
        EXPECT_GE(bin.range_mpa, 0.0);
    }
}

TEST(Rainflow, RejectsNonFiniteInput) {
    RainflowCounter counter;
    std::vector<double> reversals{0.0, std::numeric_limits<double>::infinity(), 1.0};
    EXPECT_FALSE(counter.countReversals(reversals).hasValue());
}

// ---------------------------------------------------------------------------
// AV6 - AV8: S-N curve
// ---------------------------------------------------------------------------
TEST(SNCurve, FatAtReferenceCycles) {
    SNCurve curve(validVaParameters());
    auto life = curve.evaluate(90.0);
    ASSERT_TRUE(life.contributes);
    EXPECT_NEAR(life.cycles_to_failure, 2.0e6, 1.0);
}

TEST(SNCurve, ContinuousAtKnee) {
    SNCurve curve(validVaParameters());
    const double knee = curve.kneeStressMpa();
    auto primary = curve.evaluate(knee * (1.0 + 1e-9));
    auto secondary = curve.evaluate(knee * (1.0 - 1e-9));
    ASSERT_TRUE(primary.contributes);
    ASSERT_TRUE(secondary.contributes);
    const double relative = std::abs(primary.cycles_to_failure - secondary.cycles_to_failure) /
                            primary.cycles_to_failure;
    EXPECT_LT(relative, 1e-6);
}

TEST(SNCurve, CutOffReachesNCutAndBelowIsIgnored) {
    SNCurve curve(validVaParameters());
    const double cutOff = curve.cutOffStressMpa();
    auto life = curve.evaluate(cutOff);
    ASSERT_TRUE(life.contributes);
    EXPECT_NEAR(life.cycles_to_failure, 1.0e8, 1.0);
    auto below = curve.evaluate(cutOff * 0.999);
    EXPECT_FALSE(below.contributes);
    EXPECT_DOUBLE_EQ(below.damage_per_cycle, 0.0);
}

TEST(SNCurve, BranchesAreSelectedConsistently) {
    SNCurve curve(validVaParameters());
    auto primary = curve.evaluate(curve.kneeStressMpa() * 1.5);
    auto secondary = curve.evaluate(0.5 * (curve.kneeStressMpa() + curve.cutOffStressMpa()));
    EXPECT_EQ(primary.branch, SNBranch::Primary);
    EXPECT_EQ(secondary.branch, SNBranch::Secondary);
}

TEST(SNCurve, ConstantAmplitudePlateauBelowFatigueLimit) {
    auto parameters = SNParameters::create(90.0, 3.0, 5.0, 1.0e7, 1.0e8,
                                           FatigueConvention::ConstantAmplitude);
    ASSERT_TRUE(parameters.hasValue());
    SNCurve curve(parameters.value());
    auto below = curve.evaluate(curve.kneeStressMpa() * 0.9);
    EXPECT_FALSE(below.contributes);
    EXPECT_DOUBLE_EQ(below.damage_per_cycle, 0.0);
    auto above = curve.evaluate(curve.kneeStressMpa() * 1.1);
    EXPECT_TRUE(above.contributes);
    EXPECT_EQ(above.branch, SNBranch::Primary);
}

TEST(SNCurve, RejectsInvalidParameterInvariants) {
    EXPECT_FALSE(SNParameters::create(90.0, 1.0, 5.0, 1.0e7, 1.0e8,
                                      FatigueConvention::VariableAmplitude)
                     .hasValue());
    EXPECT_FALSE(SNParameters::create(90.0, 3.0, 3.0, 1.0e7, 1.0e8,
                                      FatigueConvention::VariableAmplitude)
                     .hasValue());
    EXPECT_FALSE(SNParameters::create(90.0, 3.0, 5.0, 2.0e6, 1.0e8,
                                      FatigueConvention::VariableAmplitude)
                     .hasValue());
    EXPECT_FALSE(SNParameters::create(90.0, 3.0, 5.0, 1.0e7, 1.0e7,
                                      FatigueConvention::VariableAmplitude)
                     .hasValue());
}

// ---------------------------------------------------------------------------
// AV9: Miner damage
// ---------------------------------------------------------------------------
TEST(MinerDamage, OneBinIdentity) {
    SNCurve curve(validVaParameters());
    CycleHistogram histogram;
    CycleBin bin;
    bin.range_mpa = 100.0;
    bin.mean_mpa = 0.0;
    bin.cycles = 10.0;
    bin.full_cycles = 10;
    histogram.bins.push_back(bin);
    histogram.total_cycles = 10.0;
    MinerDamageCalculator calculator;
    auto damage = calculator.compute(histogram, curve);
    const double life = curve.evaluate(100.0).cycles_to_failure;
    EXPECT_NEAR(damage.total_damage, 10.0 / life, 1e-15 * std::max(1.0, 10.0 / life));
}

TEST(MinerDamage, ContributionIsSumOfBinsAndCriticalFlaggy) {
    SNCurve curve(validVaParameters());
    CycleHistogram histogram;
    histogram.bins.push_back(CycleBin{100.0, 0.0, 2.0, 2, 0});
    histogram.bins.push_back(CycleBin{200.0, 0.0, 1.0, 1, 0});
    histogram.total_cycles = 3.0;
    MinerDamageCalculator calculator;
    auto damage = calculator.compute(histogram, curve);
    const double expected = 2.0 / curve.evaluate(100.0).cycles_to_failure +
                            1.0 / curve.evaluate(200.0).cycles_to_failure;
    EXPECT_NEAR(damage.total_damage, expected, 1e-14);
    EXPECT_FALSE(damage.critical);
}

TEST(MinerDamage, CriticalAtUnity) {
    SNCurve curve(validVaParameters());
    const double life = curve.evaluate(100.0).cycles_to_failure;
    CycleHistogram histogram;
    histogram.bins.push_back(CycleBin{100.0, 0.0, life, static_cast<std::uint64_t>(life), 0});
    histogram.total_cycles = life;
    MinerDamageCalculator calculator;
    auto damage = calculator.compute(histogram, curve);
    EXPECT_GE(damage.total_damage, 1.0);
    EXPECT_TRUE(damage.critical);
}

TEST(MinerDamage, BelowCutOffCyclesAreCountedButContributeNothing) {
    SNCurve curve(validVaParameters());
    CycleHistogram histogram;
    histogram.bins.push_back(CycleBin{1.0, 0.0, 5.0, 5, 0});
    histogram.total_cycles = 5.0;
    MinerDamageCalculator calculator;
    auto damage = calculator.compute(histogram, curve);
    EXPECT_DOUBLE_EQ(damage.total_damage, 0.0);
    EXPECT_NEAR(damage.cycles_below_cutoff, 5.0, kEps);
}

// ---------------------------------------------------------------------------
// AV10: thickness correction
// ---------------------------------------------------------------------------
TEST(Thickness, IdentityAtReferenceThickness) {
    ThicknessCorrection correction(25.0, 0.2);
    auto factor = correction.factor(25.0);
    ASSERT_TRUE(factor.hasValue());
    EXPECT_DOUBLE_EQ(factor.value(), 1.0);
}

TEST(Thickness, AppliesOnlyAboveReferenceThickness) {
    ThicknessCorrection correction(25.0, 0.2);
    auto below = correction.factor(20.0);
    auto above = correction.factor(40.0);
    ASSERT_TRUE(below.hasValue());
    ASSERT_TRUE(above.hasValue());
    EXPECT_DOUBLE_EQ(below.value(), 1.0);
    EXPECT_LT(above.value(), 1.0);
    EXPECT_NEAR(above.value(), std::pow(25.0 / 40.0, 0.2), 1e-15);
}

TEST(Thickness, RejectsInvalidThicknessAndExponent) {
    ThicknessCorrection correction(25.0, 0.2);
    EXPECT_FALSE(correction.factor(0.0).hasValue());
    EXPECT_FALSE(correction.factor(-1.0).hasValue());
    ThicknessCorrection badExponent(25.0, -0.2);
    EXPECT_FALSE(badExponent.factor(30.0).hasValue());
}

// ---------------------------------------------------------------------------
// Stress history and pipeline
// ---------------------------------------------------------------------------
TEST(StressHistory, RejectsNonMonotonicAndDuplicateTimestamps) {
    std::vector<StressDataset::Column> columns{{"s", 0.4, {1.0, 2.0, 3.0}}};
    EXPECT_FALSE(StressDataset::create({0.0, 0.0, 1.0}, columns).hasValue());
    EXPECT_FALSE(StressDataset::create({0.0, 2.0, 1.0}, columns).hasValue());
    EXPECT_FALSE(StressDataset::create({}, columns).hasValue());
    EXPECT_FALSE(StressDataset::create({0.0, 1.0, 2.0}, {}).hasValue());
}

TEST(StressHistory, RejectsNonFiniteStressValues) {
    std::vector<StressDataset::Column> columns{
        {"s", 0.4, {1.0, std::numeric_limits<double>::quiet_NaN(), 3.0}}};
    EXPECT_FALSE(StressDataset::create({0.0, 1.0, 2.0}, columns).hasValue());
}

TEST(StressHistory, ExtrapolationIsAppliedBeforeRainflow) {
    // Quadratic field: hot-spot history is recovered exactly at x/t = 0.
    const std::vector<double> time{0.0, 0.1, 0.2, 0.3, 0.4, 0.5};
    const std::vector<double> hotSpot{0.0, 100.0, 0.0, -100.0, 0.0, 100.0};
    const double b = 20.0;
    const double c = 10.0;
    auto field = [&](double ratio, std::size_t i) {
        return hotSpot[i] + b * ratio + c * ratio * ratio;
    };
    std::vector<StressDataset::Column> columns;
    for (double ratio : {0.4, 0.9, 1.4}) {
        StressDataset::Column column;
        column.name = "s" + std::to_string(ratio);
        column.ratio_to_thickness = ratio;
        for (std::size_t i = 0; i < hotSpot.size(); ++i) {
            column.values_mpa.push_back(field(ratio, i));
        }
        columns.push_back(column);
    }
    auto dataset = StressDataset::create(time, columns, "analytical test");
    ASSERT_TRUE(dataset.hasValue());

    QuadraticExtrapolation quadratic;
    SNCurve curve(validVaParameters());
    ThicknessCorrection thickness(25.0, 0.2);
    auto result = runPipeline(dataset.value(), quadratic, {0.4, 0.9, 1.4}, curve, thickness, 25.0,
                              RainflowConvention::ThesisFourPoint);
    ASSERT_TRUE(result.hasValue());
    for (std::size_t i = 0; i < hotSpot.size(); ++i) {
        EXPECT_NEAR(result.value().hot_spot_uncorrected_mpa[i], hotSpot[i], 1e-9);
    }
    EXPECT_NEAR(result.value().hot_spot_range_uncorrected_mpa, 200.0, 1e-9);
}

TEST(Robustness, RejectsInvalidIntervals) {
    auto dataset = StressDataset::create(
        {0.0, 1.0, 2.0},
        std::vector<StressDataset::Column>{{"s", 0.4, {1.0, 2.0, 1.0}},
                                           {"t", 1.0, {1.0, 3.0, 1.0}}},
        "test");
    ASSERT_TRUE(dataset.hasValue());
    LinearExtrapolation linear;
    SNCurve curve(validVaParameters());
    ThicknessCorrection thickness(25.0, 0.2);
    RobustnessOptions options;

    std::vector<DistanceInterval> missing;
    auto noIntervals = RobustnessStudy::run(dataset.value(), linear, missing, curve, thickness, 25.0,
                                            RainflowConvention::ThesisFourPoint, options);
    EXPECT_FALSE(noIntervals.hasValue());

    std::vector<DistanceInterval> inverted{{0.4, 0.5, 0.3, true}, {1.0, 0.9, 1.1, true}};
    EXPECT_FALSE(RobustnessStudy::run(dataset.value(), linear, inverted, curve, thickness, 25.0,
                                      RainflowConvention::ThesisFourPoint, options)
                     .hasValue());

    DistanceInterval badNominal{0.4, 0.4, 0.5, true};
    badNominal.nominal = 0.6;
    std::vector<DistanceInterval> bad{badNominal, {1.0, 0.9, 1.1, true}};
    EXPECT_FALSE(RobustnessStudy::run(dataset.value(), linear, bad, curve, thickness, 25.0,
                                      RainflowConvention::ThesisFourPoint, options)
                     .hasValue());
}
