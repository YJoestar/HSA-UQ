#pragma once

#include "hsa/configuration.hpp"
#include "hsa/result.hpp"
#include "hsa/stress_history.hpp"

#include <filesystem>
#include <string>
#include <vector>

namespace hsa {

struct CsvTable {
    std::vector<std::string> headers;
    std::vector<std::vector<std::string>> rows;
    char delimiter{','};

    [[nodiscard]] int columnIndex(const std::string& name) const;
};

[[nodiscard]] Result<CsvTable> parseCsvText(const std::string& text,
                                            const std::string& sourceLabel = {});
[[nodiscard]] Result<CsvTable> loadCsvFile(const std::filesystem::path& path);

[[nodiscard]] Result<double> parseNumber(const std::string& text,
                                         const std::string& context = {});

[[nodiscard]] Result<StressDataset> buildStressDataset(
    const CsvTable& table, const StressHistorySpec& specification,
    const std::string& provenanceLabel);

} // namespace hsa
