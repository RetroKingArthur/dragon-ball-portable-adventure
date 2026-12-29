#include "Backends/Renderer/PSPGU/GuRenderer.hpp"

namespace platforms::psp {

const renderers::Pixels* GuRenderer::draw(renderers::FrameSource& source) {
    screen_.begin_drawing(canvas_.picture());
    renderer_.draw(source.line(0), source);
    return nullptr;
}

}  // namespace platforms::psp
