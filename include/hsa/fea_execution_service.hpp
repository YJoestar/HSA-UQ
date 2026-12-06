#pragma once

#include "hsa/fea.hpp"
#include "hsa/sha256.hpp"

#include <filesystem>
#include <string>
#include <vector>

namespace hsa {

class FEAExecutionService {
public:
    FEAExecutionService();

    [[nodiscard]] bool solverAvailable() const;
    [[nodiscard]] std::string solverVersion() const;
    [[nodiscard]] std::string solverPath() const;
    [[nodiscard]] std::string mesherPath() const;

    [[nodiscard]] bool mesherAvailable() const;

    [[nodiscard]] Result<FEARun> runCalculix(const std::filesystem::path& inpFile,
                                             const FEARun& run) const;

    [[nodiscard]] Result<std::vector<FEAStressSample>> parseFrdStress(
        const std::filesystem::path& frdFile,
        const std::vector<int>& nodeTags) const;

    [[nodiscard]] Result<FEAResultData> parseFrdFull(
        const std::filesystem::path& frdFile) const;

    [[nodiscard]] Result<std::string> runGmsh(
        const std::filesystem::path& geoFile,
        const std::filesystem::path& outFile,
        const std::string& format = "msh") const;

    [[nodiscard]] Result<FEAResultData> runMeshStudy(
        const std::filesystem::path& geoFile,
        const std::filesystem::path& workDir) const;

    [[nodiscard]] Result<FEAStudy> runTwelveRunExperiment(
        const std::filesystem::path& experimentDir) const;

    [[nodiscard]] std::vector<FEARun> twelveRunDefinitions(
        const std::filesystem::path& baseDir) const;

private:
    std::filesystem::path ccxPath_;
    std::filesystem::path gmshPath_;
    bool ccxAvailable_{false};
    std::string ccxVersion_;

    bool detectSolver();
    [[nodiscard]] std::string runProcess(const std::vector<std::string>& args,
                                         const std::filesystem::path& workDir) const;
    [[nodiscard]] Result<FEARun> runSingle(const FEARun& run,
                                           const std::filesystem::path& workDir,
                                           const std::filesystem::path& inpFile) const;
};

} // namespace hsa
