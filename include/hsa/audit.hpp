#pragma once

#include "hsa/assessment.hpp"

#include <filesystem>
#include <nlohmann/json.hpp>

namespace hsa {

struct AuditPaths {
    std::filesystem::path deterministic;
    std::filesystem::path volatileRecord;
};

class AuditLogger {
public:
    [[nodiscard]] static nlohmann::ordered_json deterministicRecord(
        const AssessmentResult& result);
    [[nodiscard]] static nlohmann::ordered_json volatileRecord(
        const AssessmentResult& result);

    [[nodiscard]] static Result<AuditPaths> write(
        const AssessmentResult& result, const std::filesystem::path& directory);
};

} // namespace hsa
