#include "Renderer.h"

namespace film {
void PreviewRenderer::submit(RenderRequest request, Completion complete) {
    const auto &image = request.source;
    complete(Frame{image->width, image->height, image});
}
}
