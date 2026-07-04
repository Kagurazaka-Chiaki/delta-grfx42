#include "console/adapter/headless/scene.hpp"

#include "command/text/scene_command_request.hpp"
#include "core/result.hpp"

#include <filesystem>
#include <string>
#include <utility>

#include "headless/scene_session.hpp"

namespace delta::grfx::console {
    namespace {

        [[nodiscard]] CommandReport failureReport(int exit_code, std::string message, std::string category) {
            return {
                .exit_code      = exit_code,
                .stdout_lines   = {},
                .stderr_lines   = {std::move(message)},
                .artifacts      = {},
                .error_category = std::move(category),
            };
        }

        [[nodiscard]] CommandReport commandReportFromHeadless(
            headless::HeadlessCommandReport result,
            std::string                     error_category
        ) {
            if (!result.succeeded()) {
                return failureReport(1, result.status.error().message, std::move(error_category));
            }

            return CommandReport{
                .exit_code      = 0,
                .stdout_lines   = std::move(result.stdout_lines),
                .stderr_lines   = {},
                .artifacts      = {},
                .error_category = "ok",
            };
        }

    } // namespace

    core::Status HeadlessSceneCommandAdapter::loadScene(std::filesystem::path const &path) {
        return session_.loadScene(path);
    }

    core::Status HeadlessSceneCommandAdapter::saveScene(std::filesystem::path const &path) {
        return session_.saveScene(path);
    }

    CommandReport HeadlessSceneCommandAdapter::sceneTree() const {
        return commandReportFromHeadless(session_.sceneTree(), "scene");
    }

    CommandReport HeadlessSceneCommandAdapter::select(std::string_view entity_ref) {
        return commandReportFromHeadless(session_.select(entity_ref), "scene");
    }

    CommandReport HeadlessSceneCommandAdapter::reparent(
        std::string_view    child_ref,
        std::string_view    parent_ref,
        scene::ReparentMode mode
    ) {
        return commandReportFromHeadless(session_.reparent(child_ref, parent_ref, mode), "scene");
    }

    CommandReport HeadlessSceneCommandAdapter::resetCamera(std::string_view entity_ref) {
        return commandReportFromHeadless(session_.resetCamera(entity_ref), "scene");
    }

    CommandReport HeadlessSceneCommandAdapter::execute(command::text::SceneCommandRequest const &request) {
        return commandReportFromHeadless(session_.execute(request), "scene");
    }

    bool HeadlessSceneCommandAdapter::dirty() const noexcept {
        return session_.dirty();
    }

} // namespace delta::grfx::console
