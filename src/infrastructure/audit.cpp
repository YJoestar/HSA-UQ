#include "hsa/audit.hpp"
#include "hsa/serialization.hpp"

#include <chrono>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <thread>

#if defined(_WIN32)
#include <windows.h>
#endif

namespace hsa {
namespace {

std::string utcTimestamp() {
    const auto now = std::chrono::system_clock::now();
    const std::time_t time = std::chrono::system_clock::to_time_t(now);
    std::tm utc{};
#if defined(_WIN32)
    gmtime_s(&utc, &time);
#else
    gmtime_r(&time, &utc);
#endif
    std::ostringstream out;
    out << std::put_time(&utc, "%Y-%m-%dT%H:%M:%SZ");
    return out.str();
}

std::string hostName() {
#if defined(_WIN32)
    char buffer[256] = {};
    DWORD size = static_cast<DWORD>(sizeof(buffer));
    if (GetComputerNameA(buffer, &size)) return std::string(buffer, size);
#endif
    if (const char* env = std::getenv("COMPUTERNAME")) return env;
    if (const char* env = std::getenv("HOSTNAME")) return env;
    return "unknown-host";
}

std::string operatingSystem() {
#if defined(_WIN32)
    return "Windows";
#elif defined(__linux__)
    return "Linux";
#elif defined(__APPLE__)
    return "macOS";
#else
    return "unknown";
#endif
}

} // namespace

nlohmann::ordered_json AuditLogger::deterministicRecord(const AssessmentResult& result) {
    nlohmann::ordered_json record = nlohmann::ordered_json::object();
    record["audit_type"] = "deterministic";
    record["audit_schema"] = "hsa-uq-audit/1.0";
    record["assessment_id"] = result.assessment_id;
    record["input_schema_version"] = result.configuration.schema_version;
    record["configuration_sha256"] = result.configuration_sha256;
    record["dataset_sha256"] = result.dataset_sha256;
    record["dataset_provenance"] = result.configuration.provenance.data_origin;
    record["dataset_path"] = result.dataset_path;
    record["sample_count"] = result.sample_count;
    record["configuration"] = configurationToJson(result.configuration);
    record["result"] = resultToJson(result);
    record["determinism_note"] =
        "This record contains no clocks, hostnames or random values. Floating-point results "
        "are reproducible on the same binary and platform; cross-platform bit identity is not "
        "claimed.";
    return record;
}

nlohmann::ordered_json AuditLogger::volatileRecord(const AssessmentResult& result) {
    nlohmann::ordered_json record = nlohmann::ordered_json::object();
    record["audit_type"] = "volatile";
    record["audit_schema"] = "hsa-uq-audit/1.0";
    record["assessment_id"] = result.assessment_id;
    record["timestamp_utc"] = utcTimestamp();
    record["hostname"] = hostName();
    record["operating_system"] = operatingSystem();
    record["compiler"] = result.compiler;
    record["build_type"] = result.build_type;
    record["software_version"] = result.software_version;
    record["hardware_concurrency"] = std::thread::hardware_concurrency();
    record["external_solver"] = result.configuration.provenance.solver;
    record["external_solver_version"] = result.configuration.provenance.solver_version;
    record["stress_recovery"] = result.configuration.provenance.stress_recovery;
    record["note"] = "Volatile metadata. This record is intentionally not reproducible.";
    return record;
}

Result<AuditPaths> AuditLogger::write(const AssessmentResult& result,
                                      const std::filesystem::path& directory) {
    std::error_code ec;
    std::filesystem::create_directories(directory, ec);
    if (ec) {
        return fail<AuditPaths>(ErrorCode::InternalError,
                                "Could not create output directory for audit records: " +
                                    ec.message(),
                                directory.string());
    }
    const auto deterministic = directory / "audit_deterministic.json";
    const auto volatilePath = directory / "audit_volatile.json";
    auto first = writeJsonFile(deterministic, deterministicRecord(result));
    if (!first) return first.error();
    auto second = writeJsonFile(volatilePath, volatileRecord(result));
    if (!second) return second.error();
    AuditPaths paths;
    paths.deterministic = deterministic;
    paths.volatileRecord = volatilePath;
    return ok(std::move(paths));
}

} // namespace hsa
