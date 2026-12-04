#pragma once

#include <string>

namespace hsa {

inline constexpr const char* kApplicationName = "HSA-UQ";
inline constexpr const char* kApplicationVersion = "1.0.0";
inline constexpr const char* kSchemaVersion = "1.0";
inline constexpr const char* kBuildStandard = "C++20";

struct BuildInfo {
    std::string applicationVersion{kApplicationVersion};
    std::string compiler;
    std::string buildType;
    std::string qtVersion;
    std::string operatingSystem;
    std::string gitSha;
};

BuildInfo currentBuildInfo(std::string gitSha = {});

} // namespace hsa
