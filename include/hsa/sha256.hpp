#pragma once

#include "hsa/result.hpp"

#include <filesystem>
#include <string>
#include <string_view>

namespace hsa {

[[nodiscard]] std::string sha256Hex(std::string_view data);
[[nodiscard]] Result<std::string> sha256FileHex(const std::filesystem::path& path);

} // namespace hsa
