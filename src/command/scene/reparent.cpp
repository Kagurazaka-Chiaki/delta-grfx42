#include "command/scene/reparent.hpp"

#include "command/core/context.hpp"
#include "core/result.hpp"
#include "scene/component/hierarchy/component.hpp"
#include "scene/world.hpp"

#include <optional>
#include <string_view>

namespace delta::grfx::command {

    ReparentEntityCommand::ReparentEntityCommand(
        scene::EntityId                entity,
        std::optional<scene::EntityId> parent,
        scene::ReparentMode            mode
    ) noexcept
        : entity_(entity)
        , parent_(parent)
        , mode_(mode) {
    }

    std::string_view ReparentEntityCommand::name() const noexcept {
        return "Reparent Entity";
    }

    scene::ValidationStatus ReparentEntityCommand::validate(CommandContext const &context) const {
        return scene::canSetParent(context.world, entity_, parent_);
    }

    bool ReparentEntityCommand::isNoop(CommandContext const &context) const noexcept {
        return scene::parentOf(context.world, entity_) == parent_;
    }

    CommandChangeFlags ReparentEntityCommand::execute(CommandContext &context) {
        if (isNoop(context)) {
            return CommandChangeFlags::None;
        }

        before_parent_    = scene::parentOf(context.world, entity_);
        before_transform_ = captureTransform(context.world);

        scene::ValidationStatus const status = scene::setParent(context.world, entity_, parent_, mode_);
        if (!core::ok(status)) {
            captured_ = false;
            return CommandChangeFlags::None;
        }

        after_parent_    = scene::parentOf(context.world, entity_);
        after_transform_ = captureTransform(context.world);
        captured_        = true;
        return changeFlags();
    }

    CommandChangeFlags ReparentEntityCommand::undo(CommandContext &context) {
        if (!captured_) {
            return CommandChangeFlags::None;
        }

        restoreState(context.world, before_parent_, before_transform_);
        return changeFlags();
    }

    CommandChangeFlags ReparentEntityCommand::redo(CommandContext &context) {
        if (!captured_) {
            return CommandChangeFlags::None;
        }

        restoreState(context.world, after_parent_, after_transform_);
        return changeFlags();
    }

    ReparentEntityCommand::TransformState ReparentEntityCommand::captureTransform(
        scene::World const &world
    ) const noexcept {
        if (!world.isAlive(entity_) || !world.hasComponent<scene::TransformComponent>(entity_)) {
            return {};
        }

        return TransformState{
            .had_transform = true,
            .transform     = world.component<scene::TransformComponent>(entity_),
        };
    }

    void ReparentEntityCommand::restoreState(
        scene::World                  &world,
        std::optional<scene::EntityId> parent,
        TransformState                 transform
    ) const {
        if (!world.isAlive(entity_)) {
            return;
        }

        if (transform.had_transform) {
            world.setComponent(entity_, transform.transform);
        } else {
            (void) world.removeComponent<scene::TransformComponent>(entity_);
        }

        if (parent.has_value()) {
            world.setComponent(entity_, scene::HierarchyComponent{.parent = parent});
        } else {
            (void) world.removeComponent<scene::HierarchyComponent>(entity_);
        }
    }

    CommandChangeFlags ReparentEntityCommand::changeFlags() const noexcept {
        CommandChangeFlags flags = CommandChangeFlags::Hierarchy;
        if (mode_ == scene::ReparentMode::KeepWorld) {
            flags |= CommandChangeFlags::Transform;
        }
        return flags;
    }

} // namespace delta::grfx::command
