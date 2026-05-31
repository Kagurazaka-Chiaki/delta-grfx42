#ifndef DELTA_GRFX_COMMAND_COMMAND_HPP
#define DELTA_GRFX_COMMAND_COMMAND_HPP

#include "command/core/context.hpp"
#include "core/types.hpp"
#include "scene/validation.hpp"

#include <string_view>

namespace delta::grfx::command {

    // CommandChangeFlags 描述命令影响到的高层语义域，用于通知 UI、系统和测试刷新。
    enum class CommandChangeFlags : core::u32 {
        None             = 0,
        Camera           = 1U << 0U,
        Selection        = 1U << 1U,
        Transform        = 1U << 2U,
        StaticMesh       = 1U << 3U,
        DirectionalLight = 1U << 4U,
        Identity         = 1U << 5U,
        Skybox           = 1U << 6U,
        SceneComponent   = 1U << 7U,
        Hierarchy        = 1U << 8U,
    };

    [[nodiscard]] constexpr CommandChangeFlags operator|(
        CommandChangeFlags lhs,
        CommandChangeFlags rhs
    ) noexcept {
        return static_cast<CommandChangeFlags>(
            static_cast<core::u32>(lhs) | static_cast<core::u32>(rhs)
        );
    }

    [[nodiscard]] constexpr CommandChangeFlags operator&(
        CommandChangeFlags lhs,
        CommandChangeFlags rhs
    ) noexcept {
        return static_cast<CommandChangeFlags>(
            static_cast<core::u32>(lhs) & static_cast<core::u32>(rhs)
        );
    }

    constexpr CommandChangeFlags &operator|=(CommandChangeFlags &lhs, CommandChangeFlags rhs) noexcept {
        lhs = lhs | rhs;
        return lhs;
    }

    [[nodiscard]] constexpr bool hasAny(CommandChangeFlags flags) noexcept {
        return flags != CommandChangeFlags::None;
    }

    [[nodiscard]] constexpr bool hasFlag(CommandChangeFlags flags, CommandChangeFlags flag) noexcept {
        return hasAny(flags & flag);
    }

    // Command 是 editor、脚本、CLI 和未来 AI 共享的长期 mutation 边界。
    // 具体命令必须可执行、可撤销，并暴露足够语义用于审计和历史记录。
    class Command {
      public:
        Command()                           = default;
        Command(Command const &)            = delete;
        Command &operator=(Command const &) = delete;
        Command(Command &&)                 = delete;
        Command &operator=(Command &&)      = delete;
        virtual ~Command()                  = default;

        [[nodiscard]] virtual std::string_view        name() const noexcept = 0;
        [[nodiscard]] virtual scene::ValidationStatus validate(CommandContext const &context) const;
        [[nodiscard]] virtual bool                    isNoop(CommandContext const &context) const noexcept;

        virtual CommandChangeFlags execute(CommandContext &context) = 0;
        virtual CommandChangeFlags undo(CommandContext &context)    = 0;

        // redo 重放已记录 effect；有首次分配/创建语义的命令必须显式覆盖。
        virtual CommandChangeFlags redo(CommandContext &context);
    };

} // namespace delta::grfx::command

#endif // DELTA_GRFX_COMMAND_COMMAND_HPP
