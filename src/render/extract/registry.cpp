#include "render/extract/registry.hpp"

#include "render/core/render_frame_data.hpp"
#include "scene/world.hpp"

namespace delta::grfx::render {

    void RenderExtractionRegistry::add(std::string_view name, RenderExtractorFn extractor) {
        if (extractor == nullptr) {
            return;
        }

        extractors_.push_back(RenderExtractorDesc{
            .name    = std::string{name},
            .extract = extractor,
        });
    }

    void RenderExtractionRegistry::extractAll(scene::World const &world, RenderFrameData &frame_data) const {
        for (RenderExtractorDesc const &extractor: extractors_) {
            extractor.extract(world, frame_data);
        }
    }

    std::span<RenderExtractorDesc const> RenderExtractionRegistry::extractors() const noexcept {
        return extractors_;
    }

} // namespace delta::grfx::render
