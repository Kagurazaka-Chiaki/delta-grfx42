#include "render/resource/render_resource_registry.hpp"

#include "core/logger.hpp"
#include "core/types.hpp"
#include "render/resource/material.hpp"
#include "render/resource/pipeline.hpp"
#include "render/resource/shader.hpp"
#include "shader/source.hpp"

namespace delta::grfx::render {

    void RenderResourceRegistry::clear() noexcept {
        materials_.clear();
        graphics_pipelines_.clear();
        shader_modules_.clear();
        next_resource_id_ = 1;
    }

    ShaderModuleHandle RenderResourceRegistry::createShaderModule(ShaderModuleDesc const &desc) {
        if (desc.uri.empty() && desc.source.empty()) {
            DELTA_GRFX_LOG_ERROR("Cannot create shader module without URI or source metadata.");
            return {};
        }

        if (desc.language != shader::ShaderLanguage::Glsl) {
            DELTA_GRFX_LOG_ERROR(
                "Unsupported shader language '{}'. Current runtime shader compiler only supports GLSL source.",
                shader::shaderLanguageName(desc.language)
            );
            return {};
        }

        core::u32 const id = next_resource_id_++;
        shader_modules_.insert_or_assign(id, desc);
        return ShaderModuleHandle{.id = id};
    }

    GraphicsPipelineHandle RenderResourceRegistry::createGraphicsPipeline(GraphicsPipelineDesc const &desc) {
        if (!desc.vertex_shader.isValid() || !desc.fragment_shader.isValid()) {
            DELTA_GRFX_LOG_ERROR("Cannot create graphics pipeline without vertex and fragment shader handles.");
            return {};
        }

        auto const vertex_shader   = shader_modules_.find(desc.vertex_shader.id);
        auto const fragment_shader = shader_modules_.find(desc.fragment_shader.id);
        if (vertex_shader == shader_modules_.end() || fragment_shader == shader_modules_.end()) {
            DELTA_GRFX_LOG_ERROR("Cannot create graphics pipeline from unknown shader module handles.");
            return {};
        }

        if (vertex_shader->second.stage != shader::ShaderStage::Vertex ||
            fragment_shader->second.stage != shader::ShaderStage::Fragment) {
            DELTA_GRFX_LOG_ERROR(
                "Cannot create graphics pipeline from shader stages '{}' and '{}'.",
                shader::shaderStageName(vertex_shader->second.stage),
                shader::shaderStageName(fragment_shader->second.stage)
            );
            return {};
        }

        core::u32 const id = next_resource_id_++;
        graphics_pipelines_.insert_or_assign(id, desc);
        return GraphicsPipelineHandle{.id = id};
    }

    MaterialHandle RenderResourceRegistry::createMaterial(MaterialDesc const &desc) {
        if (desc.pipeline.isValid() && !graphics_pipelines_.contains(desc.pipeline.id)) {
            DELTA_GRFX_LOG_ERROR("Cannot create material from unknown graphics pipeline handle.");
            return {};
        }

        core::u32 const id = next_resource_id_++;
        materials_.insert_or_assign(id, desc);
        return MaterialHandle{.id = id};
    }

} // namespace delta::grfx::render
