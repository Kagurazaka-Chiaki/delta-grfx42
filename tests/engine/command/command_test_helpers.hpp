#ifndef DELTA_GRFX_TESTS_ENGINE_COMMAND_COMMAND_TEST_HELPERS_HPP
#define DELTA_GRFX_TESTS_ENGINE_COMMAND_COMMAND_TEST_HELPERS_HPP

#include "camera/camera.hpp"
#include "camera/projection.hpp"
#include "command/core/command.hpp"
#include "command/core/context.hpp"
#include "math/lie/se3.hpp"

#include <string_view>
#include <vector>

namespace delta::grfx::command::test {

    [[nodiscard]] inline bool camerasEqual(camera::Camera const &lhs, camera::Camera const &rhs) noexcept {
        return math::isNearlyEqual(lhs.cameraToWorld(), rhs.cameraToWorld()) &&
               camera::projectionsNearlyEqual(lhs.projection(), rhs.projection());
    }

    class RecordingCommand : public Command {
      public:
        RecordingCommand(std::vector<int> &events, int value)
            : events_(&events)
            , value_(value) {
        }

        [[nodiscard]] std::string_view name() const noexcept override {
            return "Record";
        }

        CommandChangeFlags execute(CommandContext &) override {
            events_->push_back(value_);
            return CommandChangeFlags::Selection;
        }

        CommandChangeFlags undo(CommandContext &) override {
            events_->push_back(-value_);
            return CommandChangeFlags::Selection;
        }

      private:
        std::vector<int> *events_ = nullptr;
        int               value_  = 0;
    };

} // namespace delta::grfx::command::test

#endif // DELTA_GRFX_TESTS_ENGINE_COMMAND_COMMAND_TEST_HELPERS_HPP
