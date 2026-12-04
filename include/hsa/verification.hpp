#pragma once

#include <string>
#include <vector>

namespace hsa {

enum class VerificationStatus { Passed, Failed, NotRun, Unavailable };

struct VerificationCase {
    std::string id;
    std::string name;
    std::string category;
    VerificationStatus status{VerificationStatus::NotRun};
    std::string expected;
    std::string actual;
    std::string tolerance;
    std::string notes;
};

struct VerificationReport {
    std::vector<VerificationCase> cases;
    int passed{0};
    int failed{0};
    int notRun{0};
    [[nodiscard]] bool allPassed() const { return failed == 0 && notRun == 0; }
};

class BenchmarkRunner {
public:
    [[nodiscard]] static VerificationReport runCoreVerification();
    [[nodiscard]] static std::string statusName(VerificationStatus status);
};

} // namespace hsa
