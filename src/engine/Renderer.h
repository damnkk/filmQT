#pragma once
#include "Image.h"
#include "Parameters.h"
#include <functional>
#include <variant>

namespace film {
struct RenderRequest {
    std::uint64_t revision;
    std::uint64_t sourceId;
    ImagePtr source;
    Parameters parameters;
};

// A backend can retain its own texture, layout and synchronization metadata here.
struct GpuFrame {
    virtual ~GpuFrame() = default;
};
struct Frame {
    int width, height;
    std::variant<ImagePtr, std::shared_ptr<const GpuFrame>> data;
};
struct RenderError { std::string message; };
using RenderResult = std::variant<Frame, RenderError>;

class Renderer {
public:
    virtual ~Renderer() = default;
    using Completion = std::function<void(RenderResult)>;
    // May complete inline or on a worker. The latest request must complete.
    virtual void submit(RenderRequest request, Completion complete) = 0;
};

class PreviewRenderer final : public Renderer {
public:
    void submit(RenderRequest request, Completion complete) override;
};
}
