#include "hsa/version.hpp"

#include <utility>

namespace hsa {
namespace {

std::string compilerDescription() {
#if defined(__clang__)
    return std::string("Clang ") + __clang_version__;
#elif defined(__GNUC__)
    return std::string("GCC ") + __VERSION__;
#elif defined(_MSC_VER)
    return "MSVC " + std::to_string(_MSC_VER);
#else
    return "unknown compiler";
#endif
}

std::string buildTypeDescription() {
#if defined(NDEBUG)
    return "Release";
#else
    return "Debug";
#endif
}

std::string operatingSystem() {
#if defined(_WIN32)
    return "Windows";
#elif defined(__APPLE__)
    return "macOS";
#elif defined(__linux__)
    return "Linux";
#else
    return "unknown";
#endif
}

} // namespace

BuildInfo currentBuildInfo(std::string gitSha) {
    BuildInfo info;
    info.applicationVersion = kApplicationVersion;
    info.compiler = compilerDescription();
    info.buildType = buildTypeDescription();
    // The domain layer is intentionally Qt-free; the GUI reports its Qt runtime
    // version separately from this structure.
    info.qtVersion.clear();
    info.operatingSystem = operatingSystem();
    info.gitSha = gitSha.empty() ? "not-recorded" : std::move(gitSha);
    return info;
}

} // namespace hsa
