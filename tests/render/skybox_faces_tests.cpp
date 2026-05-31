#include "asset/texture/texture_asset.hpp"
#include "render/ibl/skybox_faces.hpp"

#include <doctest/doctest.h>

namespace delta::grfx::render {
    namespace {

        [[nodiscard]] asset::texture::TextureAssetRef faceRef(char const *uri) {
            return asset::texture::assetTextureAssetRef(uri, coordinate::TextureVOrigin::Top);
        }

        TEST_CASE("skybox faces preserve render cubemap face order") {
            SkyboxRenderItem skybox{};
            skybox.faces.right  = faceRef("content://right.png");
            skybox.faces.left   = faceRef("content://left.png");
            skybox.faces.top    = faceRef("content://top.png");
            skybox.faces.bottom = faceRef("content://bottom.png");
            skybox.faces.front  = faceRef("content://front.png");
            skybox.faces.back   = faceRef("content://back.png");

            auto const faces = skyboxFaces(skybox);

            CHECK(faces[0].canonical_uri == "content://left.png");
            CHECK(faces[1].canonical_uri == "content://right.png");
            CHECK(faces[2].canonical_uri == "content://top.png");
            CHECK(faces[3].canonical_uri == "content://bottom.png");
            CHECK(faces[4].canonical_uri == "content://front.png");
            CHECK(faces[5].canonical_uri == "content://back.png");
        }

        TEST_CASE("skybox cache key includes every face texture key") {
            SkyboxRenderItem skybox{};
            skybox.faces.right  = faceRef("content://right.png");
            skybox.faces.left   = faceRef("content://left.png");
            skybox.faces.top    = faceRef("content://top.png");
            skybox.faces.bottom = faceRef("content://bottom.png");
            skybox.faces.front  = faceRef("content://front.png");
            skybox.faces.back   = faceRef("content://back.png");

            std::string const key = skyboxTextureCacheKey(skybox);

            CHECK(key.find("content://left.png#v_origin=top|") != std::string::npos);
            CHECK(key.find("content://right.png#v_origin=top|") != std::string::npos);
            CHECK(key.find("content://top.png#v_origin=top|") != std::string::npos);
            CHECK(key.find("content://bottom.png#v_origin=top|") != std::string::npos);
            CHECK(key.find("content://front.png#v_origin=top|") != std::string::npos);
            CHECK(key.find("content://back.png#v_origin=top|") != std::string::npos);
        }

        TEST_CASE("skybox face transform rotates vertical faces only") {
            CHECK(skyboxFaceTransform(0) == rhi::TextureD4Transform::Identity);
            CHECK(skyboxFaceTransform(1) == rhi::TextureD4Transform::Identity);
            CHECK(skyboxFaceTransform(2) == rhi::TextureD4Transform::RotateCw180);
            CHECK(skyboxFaceTransform(3) == rhi::TextureD4Transform::RotateCw180);
            CHECK(skyboxFaceTransform(4) == rhi::TextureD4Transform::Identity);
            CHECK(skyboxFaceTransform(5) == rhi::TextureD4Transform::Identity);
        }

    } // namespace
} // namespace delta::grfx::render
