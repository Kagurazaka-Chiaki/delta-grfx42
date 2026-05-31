#ifndef DELTA_GRFX_RENDER_EXTRACT_REGISTRY_HPP
#define DELTA_GRFX_RENDER_EXTRACT_REGISTRY_HPP

#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace delta::grfx::scene {
    class World;
}

namespace delta::grfx::render {

    struct RenderFrameData;

    using RenderExtractorFn = void (*)(scene::World const &world, RenderFrameData &frame_data);

    struct RenderExtractorDesc {
        std::string       name;
        RenderExtractorFn extract = nullptr;
    };

    // RenderExtractionRegistry 是 render 层本地的薄抽取函数表。
    // 它只负责按注册顺序执行 extractor，不承载 scene schema、editor 或 command 语义。
    class RenderExtractionRegistry {
      public:
        void add(std::string_view name, RenderExtractorFn extractor);
        void extractAll(scene::World const &world, RenderFrameData &frame_data) const;

        [[nodiscard]] std::span<RenderExtractorDesc const> extractors() const noexcept;

      private:
        std::vector<RenderExtractorDesc> extractors_;
    };

} // namespace delta::grfx::render

#endif // DELTA_GRFX_RENDER_EXTRACT_REGISTRY_HPP
