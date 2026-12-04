#pragma once

#include "hsa/assessment.hpp"
#include "hsa/mesh_study.hpp"
#include "hsa/verification.hpp"

#include <filesystem>
#include <optional>
#include <string>

namespace hsa {

struct ReportOptions {
    std::filesystem::path outputDirectory;
    std::filesystem::path plotlyScriptPath;
    std::optional<MeshStudyResult> meshStudy;
    std::optional<VerificationReport> verification;
    std::string reportTitle;
};

struct ReportPaths {
    std::filesystem::path html;
    std::filesystem::path resultsJson;
    std::filesystem::path configurationJson;
    std::filesystem::path deterministicAudit;
    std::filesystem::path volatileAudit;
    std::filesystem::path plotlyLicense;
};

class ReportGenerator {
public:
    [[nodiscard]] static Result<ReportPaths> generate(const AssessmentResult& result,
                                                       const StressDataset& dataset,
                                                       const ReportOptions& options);
};

} // namespace hsa
