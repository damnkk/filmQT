#pragma once
#include "engine/Renderer.h"
#include <optional>

namespace film {
// Single owner thread. Renderer completions may arrive on any thread.
class Editor {
public:
    explicit Editor(Renderer &renderer);
    Editor(const Editor &) = delete;
    Editor &operator=(const Editor &) = delete;

    void open(const std::string &path);
    void setParameters(const Parameters &next);
    const Parameters &parameters() const { return settings; }
    void preview();

    struct Update {
        std::uint64_t sourceId;
        std::string path;
        RenderResult result;
    };
    bool pending() const { return waiting; }
    std::optional<Update> takeUpdate();

private:
    struct Inbox;
    std::shared_ptr<Inbox> inbox;
    Renderer &renderer;
    Parameters settings;
    ImagePtr source;
    std::string path;
    std::uint64_t sourceId = 0;
    std::uint64_t revision = 0;
    bool waiting = false;
};
}
