#ifndef DELTA_GRFX_RENDER_PREPARED_RENDER_FRAME_HPP
#define DELTA_GRFX_RENDER_PREPARED_RENDER_FRAME_HPP

#include "render/ibl/prepared_ibl_environment.hpp"

namespace delta::grfx::render {

    struct PreparedRenderFrame {
        PreparedIblEnvironment ibl;
    };

} // namespace delta::grfx::render

#endif // DELTA_GRFX_RENDER_PREPARED_RENDER_FRAME_HPP
