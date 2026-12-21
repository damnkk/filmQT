#include "editor/Editor.h"
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <thread>

using namespace film;
static void check(bool ok, const char *reason) {
    if (!ok) throw std::runtime_error(reason);
}

struct DeferredRenderer : Renderer {
    std::vector<RenderRequest> requests;
    std::vector<Completion> callbacks;
    void submit(RenderRequest request, Completion callback) override {
        requests.push_back(std::move(request));
        callbacks.push_back(std::move(callback));
    }
};

int main() {
    const std::string path = "editor-test.ppm";
    std::ofstream(path, std::ios::binary) << "P6\n1 2\n255\nabcdef";
    DeferredRenderer renderer;
    {
        Editor editor(renderer);
        auto settings = editor.parameters();
        settings.halation.halation_strength[1] = 0.125;
        editor.setParameters(settings);
        check(renderer.requests.empty(), "no request before import");
        editor.open(path);
        settings.halation.halation_strength[1] = 0.25;
        editor.setParameters(settings);
        check(renderer.requests.size() == 2, "auto preview");
        const auto &first = renderer.requests[0];
        const auto &second = renderer.requests[1];
        check(first.source == second.source && first.sourceId == second.sourceId, "shared source");
        check(first.source->rowBytes == 4 && first.source->pixels[4] == 'd', "row padding");
        check(first.parameters.halation.halation_strength[1] == 0.125 &&
              second.parameters.halation.halation_strength[1] == 0.25, "snapshot isolation");
        check(first.revision < second.revision, "request order");
        std::thread worker([&] {
            renderer.callbacks[1](Frame{1, 2, second.source});
            renderer.callbacks[0](RenderError{"stale"});
        });
        worker.join();
        auto update = editor.takeUpdate();
        check(update && std::holds_alternative<Frame>(update->result), "late frame discarded");
        check(!editor.pending() && !editor.takeUpdate(), "single delivery");

        settings.simulation.auto_preview = false;
        editor.setParameters(settings);
        check(!editor.pending(), "auto preview disabled");
        editor.preview();
        check(renderer.requests.size() == 3, "manual preview");
        renderer.callbacks[2](RenderError{"render failed"});
        check(std::get<RenderError>(editor.takeUpdate()->result).message == "render failed", "error propagation");
        editor.open(path);
        check(renderer.requests.back().sourceId == 2, "new document");
    }
    renderer.callbacks.back()(RenderError{"completion after close"});
    PreviewRenderer preview;
    Editor editor(preview);
    editor.open(path);
    check(std::get<Frame>(editor.takeUpdate()->result).height == 2, "inline preview");
    std::filesystem::remove(path);
}
