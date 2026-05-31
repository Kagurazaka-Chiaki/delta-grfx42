#include "runtime/access.hpp"

#include "engine/subsystem/asset_subsystem.hpp"
#include "engine/subsystem/input_subsystem.hpp"
#include "engine/subsystem/render_subsystem.hpp"
#include "engine/subsystem/scene_subsystem.hpp"

#include <cassert>

namespace delta::grfx::runtime {

    RuntimeAccess::RuntimeAccess(
        AssetSubsystem  &asset,
        SceneSubsystem  &scene,
        RenderSubsystem &render,
        InputSubsystem  &input
    ) noexcept
        : asset_(&asset)
        , scene_(&scene)
        , render_(&render)
        , input_(&input) {
    }

    asset::AssetServer &RuntimeAccess::assets() noexcept {
        assert(asset_ != nullptr);
        return asset_->server();
    }

    asset::AssetServer const &RuntimeAccess::assets() const noexcept {
        assert(asset_ != nullptr);
        return asset_->server();
    }

    scene::SceneServer &RuntimeAccess::scene() noexcept {
        assert(scene_ != nullptr);
        return scene_->server();
    }

    scene::SceneServer const &RuntimeAccess::scene() const noexcept {
        assert(scene_ != nullptr);
        return scene_->server();
    }

    scene::World &RuntimeAccess::world() noexcept {
        assert(scene_ != nullptr);
        return scene_->world();
    }

    scene::World const &RuntimeAccess::world() const noexcept {
        assert(scene_ != nullptr);
        return scene_->world();
    }

    render::RenderServer &RuntimeAccess::render() noexcept {
        assert(render_ != nullptr);
        return render_->server();
    }

    render::RenderServer const &RuntimeAccess::render() const noexcept {
        assert(render_ != nullptr);
        return render_->server();
    }

    input::InputSnapshot const &RuntimeAccess::input() const noexcept {
        assert(input_ != nullptr);
        return input_->snapshot();
    }

} // namespace delta::grfx::runtime
