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

// A successful submission forwards the snapshot for recording on the UI device.
struct RenderError { std::string message; };
using RenderResult = std::variant<RenderRequest, RenderError>;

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
