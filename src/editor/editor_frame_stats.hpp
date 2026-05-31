#ifndef DELTA_GRFX_EDITOR_EDITOR_FRAME_STATS_HPP
#define DELTA_GRFX_EDITOR_EDITOR_FRAME_STATS_HPP

namespace delta::grfx {

    struct EditorFrameStats {
        float delta_seconds          = 0.0F;
        float raw_delta_seconds      = 0.0F;
        float smoothed_frame_seconds = 0.0F;
        float smoothed_fps           = 0.0F;
        float elapsed_seconds        = 0.0F;
    };

} // namespace delta::grfx

#endif // DELTA_GRFX_EDITOR_EDITOR_FRAME_STATS_HPP
