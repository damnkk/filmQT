#pragma once
#include <filesystem>
#include <nlohmann/json.hpp>

namespace film {
// Preserves nested arrays and missing measurements (JSON null).
nlohmann::json loadJson(const std::filesystem::path &path);
}
