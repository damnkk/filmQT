#include "engine/Engine.h"
#include "engine/Parameters.h"
#include <filesystem>
#include "engine/Json.h"
#include <fstream>
#include <stdexcept>

using namespace film;
static void check(bool ok, const char *reason) {
    if (!ok) throw std::runtime_error(reason);
}

int main(int argc, char **argv) {
    const std::string jsonPath = "editor-test.json";
    std::ofstream(jsonPath) << R"({"data":{"density_curves":[[null,0.25,-1]]}})";
    const auto json = loadJson(jsonPath);
    const auto &row = json.at("data").at("density_curves").at(0);
    check(row.at(0).is_null() && row.at(1) == 0.25 && row.at(2) == -1, "profile data");
    std::ofstream(jsonPath) << "[1,]";
    for (int i = 0; i < 2; ++i) {
        if (i) std::filesystem::remove(jsonPath);
        bool rejected = false;
        try { loadJson(jsonPath); }
        catch (const std::runtime_error &e) {
            rejected = std::string(e.what()).find(jsonPath) != std::string::npos;
        }
        check(rejected, "malformed or missing JSON");
    }
    if (argc == 2) {
        int count = 0;
        for (const auto &file : std::filesystem::directory_iterator(argv[1])) {
            if (file.path().extension() != ".json") continue;
            const auto profile = loadJson(file.path());
            check(profile.at("info").at("stock").is_string() &&
                  profile.at("data").at("wavelengths").is_array(), "profile structure");
            ++count;
        }
        check(count > 0, "no profiles found");
    }
    const std::string path = "editor-test.ppm";
    std::ofstream(path, std::ios::binary) << "P6\n1 2\n255\nabcdef";
    const auto image = loadImage(path);
    check(image.width == 1 && image.height == 2 && image.rowBytes == 4 && image.pixels[4] == 'd', "row padding");
    auto &engine = Engine::instance();
    check(!engine.dispatchCompute({}, Engine::Trigger::Preview), "preview before import");
    check(!engine.dispatchCompute({}, Engine::Trigger::Edit), "edit before import");
    check(!engine.getResultImage(), "no result before import");
    std::filesystem::remove(path);
}
