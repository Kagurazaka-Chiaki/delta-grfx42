#ifndef DELTA_GRFX_COMMAND_PROPERTY_HPP
#define DELTA_GRFX_COMMAND_PROPERTY_HPP

#include "command/core/command.hpp"

#include <string>
#include <string_view>

namespace delta::grfx::command {

    struct PropertyPath {
        std::string value;
    };

    struct PropertyEditLabel {
        std::string value;
    };

    struct PropertyChangeDesc {
        PropertyPath       path;
        PropertyEditLabel  label;
        CommandChangeFlags change_flags = CommandChangeFlags::None;
    };

    [[nodiscard]] std::string_view propertyDisplayName(PropertyChangeDesc const &desc) noexcept;

} // namespace delta::grfx::command

#endif // DELTA_GRFX_COMMAND_PROPERTY_HPP
