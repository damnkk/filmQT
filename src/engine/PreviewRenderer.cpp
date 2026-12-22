#include "Renderer.h"

namespace film {
void PreviewRenderer::submit(RenderRequest request, Completion complete) {
    complete(std::move(request));
}
}
