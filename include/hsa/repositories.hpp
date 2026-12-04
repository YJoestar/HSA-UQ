#pragma once

#include "hsa/assessment.hpp"
#include "hsa/configuration_json.hpp"
#include "hsa/csv_io.hpp"

#include <filesystem>
#include <string>

namespace hsa {

struct LoadedDataset {
    StressDataset dataset;
    std::filesystem::path path;
    std::string sha256;
};

class DatasetRepository {
public:
    [[nodiscard]] Result<LoadedDataset> load(const StressHistorySpec& specification,
                                             const std::filesystem::path& baseDirectory,
                                             const std::string& provenanceLabel) const;
    [[nodiscard]] Result<CsvTable> preview(const std::filesystem::path& path) const;
};

class ConfigurationRepository {
public:
    [[nodiscard]] Result<LoadedConfiguration> load(const std::filesystem::path& path) const;
};

struct ExecutedAssessment {
    AssessmentResult result;
    LoadedDataset dataset;
    LoadedConfiguration configuration;
};

[[nodiscard]] Result<ExecutedAssessment> executeAssessmentFile(
    const std::filesystem::path& configurationPath);

} // namespace hsa
