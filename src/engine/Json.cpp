#include "Json.h"
#include <fstream>
#include <stdexcept>

namespace film {
nlohmann::json loadJson(const std::filesystem::path &path) {
    std::ifstream input(path, std::ios::binary);
    if (!input) throw std::runtime_error("Cannot open JSON: " + path.u8string());
    try {
        auto document = nlohmann::json::parse(input);
        if (input.bad()) throw std::runtime_error("Cannot read JSON: " + path.u8string());
        return document;
    } catch (const nlohmann::json::exception &e) {
        throw std::runtime_error(path.u8string() + ": " + e.what());
    }
}
}
