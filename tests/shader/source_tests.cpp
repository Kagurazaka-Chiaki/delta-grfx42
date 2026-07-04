#include "core/hash.hpp"
#include "shader/source.hpp"

#include <doctest/doctest.h>

#include <ostream>

namespace delta::grfx::shader {
    namespace {

        TEST_CASE("shader source ref defaults to GLSL main entry point") {
            ShaderSourceRef const source = shaderSourceRef(ShaderStage::Vertex, "shader://primitive.vert.glsl");

            CHECK(source.stage == ShaderStage::Vertex);
            CHECK(source.language == ShaderLanguage::Glsl);
            CHECK(source.toolchain == ShaderToolchain::Glsl);
            CHECK(source.canonical_uri == "shader://primitive.vert.glsl");
            CHECK(source.entry_point == "main");
        }

        TEST_CASE("shader source ref uses canonical URI as stable asset id") {
            ShaderSourceRef const source = shaderSourceRef(ShaderStage::Vertex, "shader://primitive.vert.glsl");

            CHECK(source.asset_id.isValid());
            CHECK(source.asset_id.value == core::hashString64("shader://primitive.vert.glsl"));
        }

        TEST_CASE("shader source ref can still describe future Slang source metadata") {
            ShaderSourceRef const source = shaderSourceRef(
                ShaderStage::Vertex,
                "shader://primitive.slang",
                ShaderLanguage::Slang,
                "VSMain",
                ShaderToolchain::Slang
            );

            CHECK(source.stage == ShaderStage::Vertex);
            CHECK(source.language == ShaderLanguage::Slang);
            CHECK(source.toolchain == ShaderToolchain::Slang);
            CHECK(source.canonical_uri == "shader://primitive.slang");
            CHECK(source.entry_point == "VSMain");
            CHECK(source.asset_id.value == core::hashString64("shader://primitive.slang"));
        }

        TEST_CASE("shader source ref can still describe GLSL source metadata") {
            ShaderSourceRef const source = shaderSourceRef(
                ShaderStage::Vertex,
                "shader://legacy.vert",
                ShaderLanguage::Glsl,
                "main"
            );

            CHECK(source.stage == ShaderStage::Vertex);
            CHECK(source.language == ShaderLanguage::Glsl);
            CHECK(source.toolchain == ShaderToolchain::Glsl);
            CHECK(source.canonical_uri == "shader://legacy.vert");
            CHECK(source.entry_point == "main");
            CHECK(source.asset_id.value == core::hashString64("shader://legacy.vert"));
        }

        TEST_CASE("shader source helpers expose readable names") {
            CHECK(shaderStageName(ShaderStage::Vertex) == "vertex");
            CHECK(shaderStageName(ShaderStage::Fragment) == "fragment");
            CHECK(shaderStageName(ShaderStage::Compute) == "compute");
            CHECK(shaderLanguageName(ShaderLanguage::Glsl) == "glsl");
            CHECK(shaderLanguageName(ShaderLanguage::Slang) == "slang");
            CHECK(shaderToolchainName(ShaderToolchain::Glsl) == "glsl");
            CHECK(shaderToolchainName(ShaderToolchain::Slang) == "slang");
        }

    } // namespace
} // namespace delta::grfx::shader
