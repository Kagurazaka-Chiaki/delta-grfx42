#include "command/core/registry.hpp"

#include "command/core/command.hpp"
#include "command/core/context.hpp"

#include <string>
#include <string_view>
#include <utility>

namespace delta::grfx::command {

    bool CommandRegistry::registerAction(ActionDesc desc) {
        if (desc.id.empty() || !desc.callback) {
            return false;
        }

        actions_.insert_or_assign(
            std::move(desc.id),
            Action{
                .display_name = std::move(desc.display_name),
                .callback     = std::move(desc.callback),
            }
        );
        return true;
    }

    bool CommandRegistry::hasAction(std::string_view id) const {
        return actions_.contains(std::string{id});
    }

    std::string_view CommandRegistry::actionName(std::string_view id) const {
        auto const action_it = actions_.find(std::string{id});
        if (action_it == actions_.end()) {
            return {};
        }

        return action_it->second.display_name;
    }

    CommandChangeFlags CommandRegistry::execute(std::string_view id, CommandContext &context) const {
        auto const action_it = actions_.find(std::string{id});
        if (action_it == actions_.end()) {
            return CommandChangeFlags::None;
        }

        return action_it->second.callback(context);
    }

} // namespace delta::grfx::command
