#ifndef DELTA_GRFX_COMMAND_SET_PROPERTY_HPP
#define DELTA_GRFX_COMMAND_SET_PROPERTY_HPP

#include "command/property/property.hpp"
#include "math/scalar.hpp"
#include "math/vector.hpp"
#include "scene/validation.hpp"

#include <concepts>
#include <functional>
#include <utility>

namespace delta::grfx::command {

    template<typename T>
    [[nodiscard]] bool propertyValuesEqual(T const &lhs, T const &rhs) noexcept {
        if constexpr (requires { { math::isNearlyEqual(lhs, rhs) } -> std::convertible_to<bool>; }) {
            return math::isNearlyEqual(lhs, rhs);
        } else {
            return lhs == rhs;
        }
    }

    template<typename T>
    class SetPropertyCommand : public Command {
      public:
        using Setter    = std::function<void(CommandContext &, T const &)>;
        using Validator = std::function<scene::ValidationStatus(CommandContext const &)>;

        SetPropertyCommand(
            PropertyChangeDesc desc,
            T                  before_value,
            T                  after_value,
            Setter             setter,
            Validator          validator = {}
        )
            : desc_(std::move(desc))
            , before_value_(std::move(before_value))
            , after_value_(std::move(after_value))
            , setter_(std::move(setter))
            , validator_(std::move(validator)) {
        }

        [[nodiscard]] std::string_view name() const noexcept override {
            return propertyDisplayName(desc_);
        }

        [[nodiscard]] scene::ValidationStatus validate(CommandContext const &context) const override {
            if (validator_ == nullptr) {
                return core::success<scene::ValidationErrorCode>();
            }

            return validator_(context);
        }

        [[nodiscard]] bool isNoop(CommandContext const &) const noexcept override {
            return propertyValuesEqual(before_value_, after_value_);
        }

        CommandChangeFlags execute(CommandContext &context) override {
            if (setter_ == nullptr || isNoop(context)) {
                return CommandChangeFlags::None;
            }

            setter_(context, after_value_);
            return desc_.change_flags;
        }

        CommandChangeFlags undo(CommandContext &context) override {
            if (setter_ == nullptr || isNoop(context)) {
                return CommandChangeFlags::None;
            }

            setter_(context, before_value_);
            return desc_.change_flags;
        }

        CommandChangeFlags redo(CommandContext &context) override {
            // before/after 已在构造时捕获，redo 只需重放 after state。
            return execute(context);
        }

      private:
        PropertyChangeDesc desc_;
        T                  before_value_;
        T                  after_value_;
        Setter             setter_;
        Validator          validator_;
    };

} // namespace delta::grfx::command

#endif // DELTA_GRFX_COMMAND_SET_PROPERTY_HPP
