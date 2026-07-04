#include "render/debug/frame_debug_registry.hpp"

#include <utility>

namespace delta::grfx::render {
    namespace {

        [[nodiscard]] bool matchesDebugTextureRequest(
            DebugInspectableResourceDesc const &desc,
            DebugTextureViewRequest const      &request
        ) {
            if (request.resource_id != 0) {
                return desc.id == request.resource_id;
            }
            if (!request.resource_name.empty()) {
                return desc.name == request.resource_name;
            }
            return false;
        }

    } // namespace

    void FrameDebugRegistry::beginFrame(FrameId frame_id) {
        snapshot_ = FrameDebugSnapshot{};
        texture_resources_.clear();
        snapshot_.frame_id = frame_id;
        next_resource_id_  = 1;
    }

    DebugResourceId FrameDebugRegistry::registerResource(DebugInspectableResourceDesc desc) {
        if (desc.id == 0) {
            desc.id = next_resource_id_++;
        } else if (desc.id >= next_resource_id_) {
            next_resource_id_ = desc.id + 1;
        }

        DebugResourceId const id = desc.id;
        snapshot_.resources.push_back(std::move(desc));
        return id;
    }

    DebugResourceId FrameDebugRegistry::registerTextureResource(DebugInspectableResourceDesc desc, DebugTextureResourceRef ref) {
        DebugResourceId const id = registerResource(std::move(desc));
        if (ref.texture.isValid() || ref.texture_cube.isValid()) {
            texture_resources_.insert_or_assign(id, ref);
        }
        return id;
    }

    std::optional<ResolvedDebugTextureView> FrameDebugRegistry::resolveTextureView(
        DebugTextureViewRequest const &request
    ) const {
        for (DebugInspectableResourceDesc const &desc: snapshot_.resources) {
            if (!matchesDebugTextureRequest(desc, request)) {
                continue;
            }
            if (desc.kind != DebugInspectableResourceKind::Texture2D &&
                desc.kind != DebugInspectableResourceKind::TextureCube) {
                return std::nullopt;
            }
            if (request.mip >= desc.mips || request.layer >= desc.layers) {
                return std::nullopt;
            }

            auto const texture = texture_resources_.find(desc.id);
            if (texture == texture_resources_.end()) {
                return std::nullopt;
            }

            if (desc.kind == DebugInspectableResourceKind::Texture2D && !texture->second.texture.isValid()) {
                return std::nullopt;
            }
            if (desc.kind == DebugInspectableResourceKind::TextureCube && !texture->second.texture_cube.isValid()) {
                return std::nullopt;
            }

            return ResolvedDebugTextureView{
                .desc     = desc,
                .resource = texture->second,
                .mode     = request.mode,
                .mip      = request.mip,
                .layer    = request.layer,
                .face     = request.face,
            };
        }

        return std::nullopt;
    }

    FrameDebugSnapshot FrameDebugRegistry::snapshot() const {
        return snapshot_;
    }

} // namespace delta::grfx::render
