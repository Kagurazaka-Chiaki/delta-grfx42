#ifndef DELTA_GRFX_COMMAND_REGISTRY_HPP
#define DELTA_GRFX_COMMAND_REGISTRY_HPP

#include "command/core/command.hpp"

#include <functional>
#include <string>
#include <string_view>
#include <unordered_map>

namespace delta::grfx::command {

    class CommandRegistry {
      public:
        using Callback = std::function<CommandChangeFlags(CommandContext &)>;

        struct ActionDesc {
            std::string id;
            std::string display_name;
            Callback    callback;
        };

        [[nodiscard]] bool               registerAction(ActionDesc desc);
        [[nodiscard]] bool               hasAction(std::string_view id) const;
        [[nodiscard]] std::string_view   actionName(std::string_view id) const;
        [[nodiscard]] CommandChangeFlags execute(std::string_view id, CommandContext &context) const;

      private:
        struct Action {
            std::string display_name;
            Callback    callback;
        };

        std::unordered_map<std::string, Action> actions_;
    };

} // namespace delta::grfx::command

#endif // DELTA_GRFX_COMMAND_REGISTRY_HPP
