#include "console/core/registry.hpp"

#include <string>
#include <unordered_set>
#include <utility>

namespace delta::grfx::console {

    bool CommandRegistry::registerCommand(CommandSpec spec, CommandExecutor executor) {
        if (spec.name.empty() || !executor) {
            return false;
        }
        if (name_to_index_.contains(spec.name)) {
            return false;
        }

        std::unordered_set<std::string> local_names;
        local_names.insert(spec.name);
        for (std::string const &alias: spec.aliases) {
            if (alias.empty() || name_to_index_.contains(alias) || !local_names.insert(alias).second) {
                return false;
            }
        }

        std::size_t const index = commands_.size();
        RegisteredCommand command{
            .spec     = spec,
            .executor = std::move(executor),
        };

        specs_.push_back(std::move(spec));
        commands_.push_back(std::move(command));
        name_to_index_[commands_.back().spec.name] = index;
        for (std::string const &alias: commands_.back().spec.aliases) {
            if (!alias.empty()) {
                name_to_index_[alias] = index;
            }
        }
        return true;
    }

    RegisteredCommand const *CommandRegistry::find(std::string const &name) const noexcept {
        auto const found = name_to_index_.find(name);
        if (found == name_to_index_.end() || found->second >= commands_.size()) {
            return nullptr;
        }

        return &commands_[found->second];
    }

    std::span<CommandSpec const> CommandRegistry::commands() const noexcept {
        return specs_;
    }

} // namespace delta::grfx::console
