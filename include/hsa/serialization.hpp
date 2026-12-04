#pragma once

#include "hsa/assessment.hpp"

#include <filesystem>
#include <nlohmann/json.hpp>
#include <string>

namespace hsa {

[[nodiscard]] nlohmann::ordered_json configurationToJson(
    const AssessmentConfiguration& configuration);
[[nodiscard]] nlohmann::ordered_json resultToJson(const AssessmentResult& result);
[[nodiscard]] Result<void> writeJsonFile(const std::filesystem::path& path,
                                         const nlohmann::json& document);
[[nodiscard]] Result<void> writeResultCsvFiles(const AssessmentResult& result,
                                               const std::filesystem::path& directory);
[[nodiscard]] Result<void> writeHotSpotHistoryCsv(const StressDataset& dataset,
                                                  const AssessmentResult& result,
                                                  const std::filesystem::path& directory);

} // namespace hsa
