#include "hsa/csv_io.hpp"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace hsa {
namespace {

std::string trim(const std::string& value) {
    const auto first = value.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return {};
    const auto last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1);
}

char detectDelimiter(const std::string& line) {
    const char candidates[] = {',', ';', '\t'};
    char best = ',';
    std::size_t bestCount = 0;
    for (char candidate : candidates) {
        const std::size_t count = static_cast<std::size_t>(
            std::count(line.begin(), line.end(), candidate));
        if (count > bestCount) {
            bestCount = count;
            best = candidate;
        }
    }
    return best;
}

std::vector<std::string> splitRecord(const std::string& line, char delimiter,
                                     const std::string& context) {
    std::vector<std::string> fields;
    fields.reserve(static_cast<std::size_t>(
        std::count(line.begin(), line.end(), delimiter) + 1));
    std::string current;
    bool quoted = false;
    for (std::size_t i = 0; i < line.size(); ++i) {
        const char c = line[i];
        if (quoted) {
            if (c == '"') {
                if (i + 1 < line.size() && line[i + 1] == '"') {
                    current.push_back('"');
                    ++i;
                } else {
                    quoted = false;
                }
            } else {
                current.push_back(c);
            }
        } else if (c == '"') {
            quoted = true;
        } else if (c == delimiter) {
            fields.push_back(current);
            current.clear();
        } else {
            current.push_back(c);
        }
    }
    if (quoted) throw std::runtime_error("Unterminated quoted field in " + context);
    fields.push_back(current);
    return fields;
}

} // namespace

int CsvTable::columnIndex(const std::string& name) const {
    auto it = std::find(headers.begin(), headers.end(), name);
    if (it == headers.end()) return -1;
    return static_cast<int>(std::distance(headers.begin(), it));
}

Result<double> parseNumber(const std::string& text, const std::string& context) {
    const std::string value = trim(text);
    if (value.empty()) {
        return fail<double>(ErrorCode::InputDataError, "Empty numeric field", context);
    }
    double parsed = 0.0;
    const char* begin = value.data();
    const char* end = value.data() + value.size();
    auto result = std::from_chars(begin, end, parsed, std::chars_format::general);
    if (result.ec != std::errc() || result.ptr != end) {
        return fail<double>(ErrorCode::InputDataError, "Non-numeric value", context + ": " + value);
    }
    if (!std::isfinite(parsed)) {
        return fail<double>(ErrorCode::NumericalError, "NaN or infinity is not allowed",
                            context + ": " + value);
    }
    return ok(parsed);
}

Result<CsvTable> parseCsvText(const std::string& rawText, const std::string& sourceLabel) {
    std::string text = rawText;
    if (text.size() >= 3 && static_cast<unsigned char>(text[0]) == 0xEF &&
        static_cast<unsigned char>(text[1]) == 0xBB &&
        static_cast<unsigned char>(text[2]) == 0xBF) {
        text.erase(0, 3);
    }
    std::istringstream input(text);
    std::vector<std::string> lines;
    lines.reserve(static_cast<std::size_t>(std::count(text.begin(), text.end(), '\n') + 1));
    std::string line;
    while (std::getline(input, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (trim(line).empty()) continue;
        lines.push_back(line);
    }
    if (lines.empty()) {
        return fail<CsvTable>(ErrorCode::InputDataError, "CSV file is empty", sourceLabel);
    }

    const char delimiter = detectDelimiter(lines.front());
    CsvTable table;
    table.delimiter = delimiter;
    try {
        for (const auto& header : splitRecord(lines.front(), delimiter, "header")) {
            std::string name = trim(header);
            if (name.empty()) {
                return fail<CsvTable>(ErrorCode::InputDataError,
                                      "CSV header contains an empty column name", sourceLabel);
            }
            if (std::find(table.headers.begin(), table.headers.end(), name) !=
                table.headers.end()) {
                return fail<CsvTable>(ErrorCode::InputDataError,
                                      "CSV header contains a duplicate column", name);
            }
            table.headers.push_back(name);
        }
        if (table.headers.size() < 2) {
            return fail<CsvTable>(ErrorCode::InputDataError,
                                  "CSV file must contain a time column and at least one stress "
                                  "column",
                                  sourceLabel);
        }
        table.rows.reserve(lines.size() > 0 ? lines.size() - 1 : 0);
        for (std::size_t lineIndex = 1; lineIndex < lines.size(); ++lineIndex) {
            auto fields = splitRecord(lines[lineIndex], delimiter,
                                      "row " + std::to_string(lineIndex + 1));
            if (fields.size() != table.headers.size()) {
                return fail<CsvTable>(
                    ErrorCode::InputDataError, "CSV row has the wrong number of fields",
                    sourceLabel + ", row " + std::to_string(lineIndex + 1) + ": expected " +
                        std::to_string(table.headers.size()) + ", got " +
                        std::to_string(fields.size()));
            }
            table.rows.push_back(std::move(fields));
        }
    } catch (const std::exception& ex) {
        return fail<CsvTable>(ErrorCode::InputDataError, ex.what(), sourceLabel);
    }

    if (table.rows.empty()) {
        return fail<CsvTable>(ErrorCode::InputDataError, "CSV file has no data rows", sourceLabel);
    }
    return ok(std::move(table));
}

Result<CsvTable> loadCsvFile(const std::filesystem::path& path) {
    std::ifstream stream(path, std::ios::binary);
    if (!stream) {
        return fail<CsvTable>(ErrorCode::InputDataError, "Could not open CSV file",
                              path.string());
    }
    std::string text((std::istreambuf_iterator<char>(stream)),
                     std::istreambuf_iterator<char>());
    return parseCsvText(text, path.string());
}

Result<StressDataset> buildStressDataset(const CsvTable& table,
                                         const StressHistorySpec& specification,
                                         const std::string& provenanceLabel) {
    const int timeIndex = table.columnIndex(specification.time_column);
    if (timeIndex < 0) {
        return fail<StressDataset>(ErrorCode::InputDataError, "Time column is missing from CSV",
                                   specification.time_column);
    }
    std::vector<double> time;
    time.reserve(table.rows.size());
    for (std::size_t i = 0; i < table.rows.size(); ++i) {
        auto parsed = parseNumber(table.rows[i][static_cast<std::size_t>(timeIndex)],
                                  specification.time_column + " row " + std::to_string(i + 2));
        if (!parsed) return parsed.error();
        time.push_back(parsed.value());
    }

    std::vector<StressDataset::Column> columns;
    std::vector<std::string> usedNames;
    for (const auto& mapping : specification.columns) {
        const int index = table.columnIndex(mapping.column_name);
        if (index < 0) {
            return fail<StressDataset>(ErrorCode::InputDataError,
                                       "Stress column is missing from CSV",
                                       mapping.column_name);
        }
        if (std::find(usedNames.begin(), usedNames.end(), mapping.column_name) !=
            usedNames.end()) {
            return fail<StressDataset>(ErrorCode::InputDataError,
                                       "Stress column is mapped more than once",
                                       mapping.column_name);
        }
        usedNames.push_back(mapping.column_name);

        StressDataset::Column column;
        column.name = mapping.column_name;
        column.ratio_to_thickness = mapping.ratio_to_thickness;
        column.values_mpa.reserve(table.rows.size());
        for (std::size_t i = 0; i < table.rows.size(); ++i) {
            auto parsed = parseNumber(
                table.rows[i][static_cast<std::size_t>(index)],
                mapping.column_name + " row " + std::to_string(i + 2));
            if (!parsed) return parsed.error();
            column.values_mpa.push_back(parsed.value());
        }
        columns.push_back(std::move(column));
    }

    return StressDataset::create(std::move(time), std::move(columns), provenanceLabel);
}

} // namespace hsa
