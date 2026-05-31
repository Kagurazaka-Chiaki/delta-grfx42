#include "ui/imgui_layer.hpp"

#include "platform/glfw/glfw_window.hpp"
#include "platform/window.hpp"

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>

#include <filesystem>
#include <system_error>

namespace delta::grfx {
    namespace {

        constexpr char kGlslVersion[] = "#version 330";

        [[nodiscard]] bool pathExists(std::filesystem::path const &path) {
            std::error_code error_code;
            bool const      exists = std::filesystem::exists(path, error_code);
            return exists && !error_code;
        }

        float resolvedDpiScale(Window const &window, ImGuiLayerConfig config) {
            if (config.dpi_scale > 0.0F) {
                return config.dpi_scale;
            }

            if (!config.scale_with_window_dpi) {
                return 1.0F;
            }

            ContentScale const content_scale = window.contentScale();
            return content_scale.x > content_scale.y ? content_scale.x : content_scale.y;
        }

        std::filesystem::path resolvedFontPath(ImGuiLayerConfig const &config) {
            std::filesystem::path font_path{config.font_path};
            if (pathExists(font_path)) {
                return font_path;
            }

            return font_path;
        }

        void loadFont(ImGuiIO &io, ImGuiLayerConfig const &config) {
            if (!config.font_path.empty() && config.font_size > 0.0F) {
                std::filesystem::path const font_path = resolvedFontPath(config);
                if (pathExists(font_path)) {
                    if (io.Fonts->AddFontFromFileTTF(font_path.string().c_str(), config.font_size) != nullptr) {
                        return;
                    }
                }
            }

            io.Fonts->AddFontDefaultVector();
        }

        void applyEditorStyle(ImGuiStyle &style) {
            style.WindowPadding     = ImVec2{8.0F, 8.0F};
            style.FramePadding      = ImVec2{7.0F, 4.0F};
            style.CellPadding       = ImVec2{6.0F, 4.0F};
            style.ItemSpacing       = ImVec2{8.0F, 5.0F};
            style.ItemInnerSpacing  = ImVec2{6.0F, 4.0F};
            style.IndentSpacing     = 18.0F;
            style.ScrollbarSize     = 13.0F;
            style.GrabMinSize       = 8.0F;
            style.WindowBorderSize  = 1.0F;
            style.ChildBorderSize   = 1.0F;
            style.PopupBorderSize   = 1.0F;
            style.FrameBorderSize   = 0.0F;
            style.WindowRounding    = 0.0F;
            style.ChildRounding     = 3.0F;
            style.FrameRounding     = 3.0F;
            style.PopupRounding     = 3.0F;
            style.ScrollbarRounding = 3.0F;
            style.GrabRounding      = 3.0F;
            style.TabRounding       = 3.0F;

            ImVec4 *colors                  = style.Colors;
            colors[ImGuiCol_Text]           = ImVec4{0.88F, 0.90F, 0.92F, 1.00F};
            colors[ImGuiCol_TextDisabled]   = ImVec4{0.50F, 0.55F, 0.59F, 1.00F};
            colors[ImGuiCol_WindowBg]       = ImVec4{0.09F, 0.10F, 0.11F, 1.00F};
            colors[ImGuiCol_ChildBg]        = ImVec4{0.11F, 0.12F, 0.13F, 1.00F};
            colors[ImGuiCol_PopupBg]        = ImVec4{0.12F, 0.13F, 0.14F, 1.00F};
            colors[ImGuiCol_Border]         = ImVec4{0.22F, 0.24F, 0.27F, 1.00F};
            colors[ImGuiCol_FrameBg]        = ImVec4{0.15F, 0.16F, 0.18F, 1.00F};
            colors[ImGuiCol_FrameBgHovered] = ImVec4{0.20F, 0.23F, 0.26F, 1.00F};
            colors[ImGuiCol_FrameBgActive]  = ImVec4{0.24F, 0.28F, 0.32F, 1.00F};
            colors[ImGuiCol_TitleBg]        = ImVec4{0.10F, 0.11F, 0.12F, 1.00F};
            colors[ImGuiCol_TitleBgActive]  = ImVec4{0.14F, 0.16F, 0.18F, 1.00F};
            colors[ImGuiCol_MenuBarBg]      = ImVec4{0.10F, 0.11F, 0.12F, 1.00F};
            colors[ImGuiCol_Header]         = ImVec4{0.19F, 0.23F, 0.27F, 1.00F};
            colors[ImGuiCol_HeaderHovered]  = ImVec4{0.25F, 0.31F, 0.36F, 1.00F};
            colors[ImGuiCol_HeaderActive]   = ImVec4{0.29F, 0.36F, 0.42F, 1.00F};
            colors[ImGuiCol_Button]         = ImVec4{0.18F, 0.21F, 0.24F, 1.00F};
            colors[ImGuiCol_ButtonHovered]  = ImVec4{0.24F, 0.29F, 0.34F, 1.00F};
            colors[ImGuiCol_ButtonActive]   = ImVec4{0.29F, 0.35F, 0.41F, 1.00F};
            colors[ImGuiCol_Tab]            = ImVec4{0.13F, 0.15F, 0.17F, 1.00F};
            colors[ImGuiCol_TabHovered]     = ImVec4{0.26F, 0.32F, 0.38F, 1.00F};
            colors[ImGuiCol_TabActive]      = ImVec4{0.18F, 0.22F, 0.26F, 1.00F};
            colors[ImGuiCol_DockingPreview] = ImVec4{0.36F, 0.57F, 0.77F, 0.70F};
        }

        void applyMultiViewportStyle(ImGuiStyle &style) {
            style.WindowRounding              = 0.0F;
            style.Colors[ImGuiCol_WindowBg].w = 1.0F;
        }

    } // namespace

    ImGuiLayer::~ImGuiLayer() {
        shutdown();
    }

    core::Status ImGuiLayer::initialize(Window &window, ImGuiLayerConfig config) {
        if (initialized_) {
            return {};
        }

        GLFWwindow *native_window = platform::glfw::nativeWindow(window);
        if (native_window == nullptr) {
            return core::fail(core::ErrorCode::RuntimeError, "ImGui GLFW backend requires a valid GLFW window.");
        }

        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGui::StyleColorsDark();
        applyEditorStyle(ImGui::GetStyle());

        config_ = config;

        ImGuiIO &io = ImGui::GetIO();
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
        io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
        if (config_.enable_multi_viewport) {
            io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;
            applyMultiViewportStyle(ImGui::GetStyle());
        }
        if (!config_.persist_layout) {
            io.IniFilename = nullptr;
        }

        loadFont(io, config_);

        float const dpi_scale = resolvedDpiScale(window, config_);
        ImGuiStyle &style     = ImGui::GetStyle();
        style.FontScaleDpi    = dpi_scale;
        style.ScaleAllSizes(dpi_scale);

        if (!ImGui_ImplGlfw_InitForOpenGL(native_window, true)) {
            ImGui::DestroyContext();
            return core::fail(core::ErrorCode::RuntimeError, "Failed to initialize ImGui GLFW backend.");
        }

        if (!ImGui_ImplOpenGL3_Init(kGlslVersion)) {
            ImGui_ImplGlfw_Shutdown();
            ImGui::DestroyContext();
            return core::fail(core::ErrorCode::RuntimeError, "Failed to initialize ImGui OpenGL backend.");
        }

        initialized_ = true;
        return {};
    }

    void ImGuiLayer::shutdown() {
        if (!initialized_) {
            return;
        }

        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();
        initialized_ = false;
    }

    void ImGuiLayer::beginFrame() {
        if (!initialized_) {
            return;
        }

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();
    }

    void ImGuiLayer::render() {
        if (!initialized_) {
            return;
        }

        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        if ((ImGui::GetIO().ConfigFlags & ImGuiConfigFlags_ViewportsEnable) != 0) {
            GLFWwindow *backup_context = glfwGetCurrentContext();
            ImGui::UpdatePlatformWindows();
            ImGui::RenderPlatformWindowsDefault();
            glfwMakeContextCurrent(backup_context);
        }
    }

} // namespace delta::grfx
