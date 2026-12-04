#pragma once
// Wrapper so that <nlohmann/json.hpp> resolves to the vendored single-header
// library checked into this repository, keeping builds reproducible offline.
#include "hsa/infrastructure/json.hpp"
