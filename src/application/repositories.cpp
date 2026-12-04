#include "hsa/repositories.hpp"
#include "hsa/assessment.hpp"
#include "hsa/sha256.hpp"

namespace hsa {

Result<LoadedDataset> DatasetRepository::load(const StressHistorySpec& specification,
                                              const std::filesystem::path& baseDirectory,
                                              const std::string& provenanceLabel) const {
    std::filesystem::path file(specification.file);
    if (file.is_relative()) file = baseDirectory / file;
    file = file.lexically_normal();

    auto table = loadCsvFile(file);
    if (!table) return table.error();
    auto dataset = buildStressDataset(table.value(), specification, provenanceLabel);
    if (!dataset) return dataset.error();
    auto hash = sha256FileHex(file);
    if (!hash) return hash.error();

    LoadedDataset loaded;
    loaded.dataset = std::move(dataset.value());
    loaded.path = file;
    loaded.sha256 = hash.value();
    return ok(std::move(loaded));
}

Result<CsvTable> DatasetRepository::preview(const std::filesystem::path& path) const {
    return loadCsvFile(path);
}

Result<LoadedConfiguration> ConfigurationRepository::load(
    const std::filesystem::path& path) const {
    return loadConfigurationFile(path);
}

Result<ExecutedAssessment> executeAssessmentFile(
    const std::filesystem::path& configurationPath) {
    ConfigurationRepository configurations;
    auto loadedConfig = configurations.load(configurationPath);
    if (!loadedConfig) return loadedConfig.error();

    const auto& config = loadedConfig.value().config;
    DatasetRepository datasets;
    auto loadedDataset = datasets.load(
        config.stress_history, loadedConfig.value().configurationPath.parent_path(),
        config.provenance.data_origin + " dataset: " + config.stress_history.file);
    if (!loadedDataset) return loadedDataset.error();

    auto hash = sha256FileHex(loadedConfig.value().configurationPath);
    if (!hash) return hash.error();

    AssessmentService service;
    auto result = service.run(config, loadedDataset.value().dataset,
                              loadedDataset.value().path.string(),
                              loadedConfig.value().configurationPath.string(), hash.value(),
                              loadedDataset.value().sha256);
    if (!result) return result.error();

    ExecutedAssessment executed;
    executed.result = std::move(result.value());
    executed.dataset = std::move(loadedDataset.value());
    executed.configuration = std::move(loadedConfig.value());
    return ok(std::move(executed));
}

} // namespace hsa
