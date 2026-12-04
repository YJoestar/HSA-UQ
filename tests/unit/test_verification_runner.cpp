#include "hsa/verification.hpp"

#include <gtest/gtest.h>

using namespace hsa;

TEST(VerificationRunner, AllMandatoryChecksPass) {
    const auto report = BenchmarkRunner::runCoreVerification();
    EXPECT_EQ(report.failed, 0);
    EXPECT_EQ(report.notRun, 0);
    EXPECT_TRUE(report.allPassed());
    EXPECT_GE(report.passed, 12);
}

TEST(VerificationRunner, ContainsEveryMandatoryAnalyticalCase) {
    const auto report = BenchmarkRunner::runCoreVerification();
    for (const char* id : {"AV1", "AV2", "AV3", "AV4", "AV5", "AV6", "AV7", "AV8", "AV9",
                           "AV10"}) {
        bool found = false;
        for (const auto& item : report.cases) {
            if (item.id == id) {
                found = true;
                EXPECT_EQ(item.status, VerificationStatus::Passed) << id;
            }
        }
        EXPECT_TRUE(found) << "missing verification case " << id;
    }
}

TEST(VerificationRunner, StatusNamesAreStable) {
    EXPECT_EQ(BenchmarkRunner::statusName(VerificationStatus::Passed), "PASS");
    EXPECT_EQ(BenchmarkRunner::statusName(VerificationStatus::Failed), "FAIL");
    EXPECT_EQ(BenchmarkRunner::statusName(VerificationStatus::NotRun), "NOT RUN");
    EXPECT_EQ(BenchmarkRunner::statusName(VerificationStatus::Unavailable), "UNAVAILABLE");
}
