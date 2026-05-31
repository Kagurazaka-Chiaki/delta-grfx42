#include "command/property/property.hpp"

namespace delta::grfx::command {

    std::string_view propertyDisplayName(PropertyChangeDesc const &desc) noexcept {
        if (!desc.label.value.empty()) {
            return desc.label.value;
        }

        if (!desc.path.value.empty()) {
            return desc.path.value;
        }

        return "Set Property";
    }

} // namespace delta::grfx::command
