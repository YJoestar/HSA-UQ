#pragma once

#include "hsa/configuration.hpp"

#include <filesystem>
#include <nlohmann/json.hpp>
#include <string>

namespace hsa {

struct LoadedConfiguration {
    AssessmentConfiguration config;
    nlohmann::json source;
    std::filesystem::path configurationPath;
    std::filesystem::path datasetPath;
};

[[nodiscard]] Result<AssessmentConfiguration> parseConfigurationJson(
    const nlohmann::json& document, const std::string& sourceLabel = {});

[[nodiscard]] Result<LoadedConfiguration> loadConfigurationFile(
    const std::filesystem::path& path);

} // namespace hsa
