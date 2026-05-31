#ifndef DELTA_GRFX_RENDER_RESOURCE_SHADER_HPP
#define DELTA_GRFX_RENDER_RESOURCE_SHADER_HPP

#include "core/types.hpp"
#include "shader/source.hpp"

#include <string>

namespace delta::grfx::render {

    // ShaderModuleHandle 是 render 语义层的 shader module 标识，不直接代表后端 shader 对象。
    struct ShaderModuleHandle {
        core::u32 id = 0;

        [[nodiscard]] bool isValid() const noexcept {
            return id != 0;
        }
    };

    // ShaderModuleDesc 描述 shader module 的稳定来源与入口信息，后端编译产物由后续 cache 层派生。
    struct ShaderModuleDesc {
        shader::ShaderStage    stage    = shader::ShaderStage::Vertex;
        shader::ShaderLanguage language = shader::ShaderLanguage::Glsl;
        std::string            uri;
        std::string            source;
        std::string            entry_point = "main";
    };

} // namespace delta::grfx::render

#endif // DELTA_GRFX_RENDER_RESOURCE_SHADER_HPP
