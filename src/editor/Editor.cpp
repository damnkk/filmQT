#include "Editor.h"
#include <mutex>

namespace film {
struct Editor::Inbox {
    std::mutex mutex;
    std::uint64_t expected = 0;
    std::optional<RenderResult> ready;
};

Editor::Editor(Renderer &renderer) : inbox(std::make_shared<Inbox>()), renderer(renderer) {}

void Editor::open(const std::string &file) {
    source = loadImage(file);
    path = file;
    ++sourceId;
    preview();
}

void Editor::setParameters(const Parameters &next) {
    settings = next;
    if (settings.simulation.auto_preview) preview();
}

void Editor::preview() {
    if (!source) return;
    const auto id = ++revision;
    {
        std::lock_guard lock(inbox->mutex);
        inbox->expected = id;
        inbox->ready.reset();
    }
    waiting = true;
    auto complete = [weak = std::weak_ptr<Inbox>(inbox), id](RenderResult result) {
        if (auto box = weak.lock()) {
            std::lock_guard lock(box->mutex);
            if (box->expected == id && !box->ready)
                box->ready = std::move(result);
        }
    };
    try {
        renderer.submit({id, sourceId, source, settings}, complete);
    } catch (const std::exception &e) {
        complete(RenderError{e.what()});
    }
}

std::optional<Editor::Update> Editor::takeUpdate() {
    std::lock_guard lock(inbox->mutex);
    if (!inbox->ready) return std::nullopt;
    Update update{sourceId, path, std::move(*inbox->ready)};
    inbox->ready.reset();
    inbox->expected = 0;
    waiting = false;
    return update;
}
}
