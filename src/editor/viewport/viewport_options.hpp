#ifndef DELTA_GRFX_EDITOR_VIEWPORT_VIEWPORT_OPTIONS_HPP
#define DELTA_GRFX_EDITOR_VIEWPORT_VIEWPORT_OPTIONS_HPP

namespace delta::grfx::editor::viewport {

    enum class ViewportAspectMode {
        Free,
        Ratio16x9,
        Ratio16x10,
        Ratio4x3,
        Square,
    };

    enum class ViewportResolutionMode {
        Free,
        Resolution1280x720,
        Resolution1920x1080,
        Resolution2560x1440,
        Resolution3840x2160,
    };

    enum class ViewportCameraRigMode {
        Orbit,
        FreeLook,
    };

    struct ViewportResolutionExtent {
        int width  = 0;
        int height = 0;
    };

    [[nodiscard]] constexpr char const *viewportAspectModeName(ViewportAspectMode mode) {
        switch (mode) {
            case ViewportAspectMode::Free:
                return "Free";
            case ViewportAspectMode::Ratio16x9:
                return "16:9";
            case ViewportAspectMode::Ratio16x10:
                return "16:10";
            case ViewportAspectMode::Ratio4x3:
                return "4:3";
            case ViewportAspectMode::Square:
                return "1:1";
        }

        return "Free";
    }

    [[nodiscard]] constexpr float viewportAspectRatio(ViewportAspectMode mode) {
        switch (mode) {
            case ViewportAspectMode::Free:
                return 0.0F;
            case ViewportAspectMode::Ratio16x9:
                return 16.0F / 9.0F;
            case ViewportAspectMode::Ratio16x10:
                return 16.0F / 10.0F;
            case ViewportAspectMode::Ratio4x3:
                return 4.0F / 3.0F;
            case ViewportAspectMode::Square:
                return 1.0F;
        }

        return 0.0F;
    }

    [[nodiscard]] constexpr char const *viewportResolutionModeName(ViewportResolutionMode mode) {
        switch (mode) {
            case ViewportResolutionMode::Free:
                return "Free";
            case ViewportResolutionMode::Resolution1280x720:
                return "1280x720";
            case ViewportResolutionMode::Resolution1920x1080:
                return "1920x1080";
            case ViewportResolutionMode::Resolution2560x1440:
                return "2560x1440";
            case ViewportResolutionMode::Resolution3840x2160:
                return "3840x2160";
        }

        return "Free";
    }

    [[nodiscard]] constexpr ViewportResolutionExtent viewportResolutionExtent(ViewportResolutionMode mode) {
        switch (mode) {
            case ViewportResolutionMode::Free:
                return {};
            case ViewportResolutionMode::Resolution1280x720:
                return ViewportResolutionExtent{.width = 1280, .height = 720};
            case ViewportResolutionMode::Resolution1920x1080:
                return ViewportResolutionExtent{.width = 1920, .height = 1080};
            case ViewportResolutionMode::Resolution2560x1440:
                return ViewportResolutionExtent{.width = 2560, .height = 1440};
            case ViewportResolutionMode::Resolution3840x2160:
                return ViewportResolutionExtent{.width = 3840, .height = 2160};
        }

        return {};
    }

    [[nodiscard]] constexpr char const *viewportCameraRigModeName(ViewportCameraRigMode mode) {
        switch (mode) {
            case ViewportCameraRigMode::Orbit:
                return "Orbit";
            case ViewportCameraRigMode::FreeLook:
                return "Free Look";
        }

        return "Orbit";
    }

} // namespace delta::grfx::editor::viewport

#endif // DELTA_GRFX_EDITOR_VIEWPORT_VIEWPORT_OPTIONS_HPP
