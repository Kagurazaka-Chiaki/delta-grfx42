#ifndef DELTA_GRFX_FEATURE_SKYBOX_PRESET_HPP
#define DELTA_GRFX_FEATURE_SKYBOX_PRESET_HPP

#include "scene/entity_preset.hpp"

#include <string>
#include <utility>

#include "feature/skybox/component.hpp"

namespace delta::grfx::scene {

    class SkyboxPresetBuilder {
      public:
        explicit SkyboxPresetBuilder(std::string name)
            : builder_(scene::entityPreset(std::move(name))) {
        }

        SkyboxPresetBuilder &enabled(bool enabled) {
            component_.enabled = enabled;
            return *this;
        }

        SkyboxPresetBuilder &faces(SkyboxFaceSet faces) {
            component_.faces = std::move(faces);
            return *this;
        }

        SkyboxPresetBuilder &directory(std::string canonical_directory_uri) {
            component_.faces = skyboxFaceSetFromDirectory(std::move(canonical_directory_uri));
            return *this;
        }

        SkyboxPresetBuilder &environmentMap(asset::texture::TextureAssetRef environment_map) {
            component_.environment_map = std::move(environment_map);
            return *this;
        }

        SkyboxPresetBuilder &skyColor(math::Vec3 color) {
            component_.sky_color = color;
            return *this;
        }

        SkyboxPresetBuilder &groundColor(math::Vec3 color) {
            component_.ground_color = color;
            return *this;
        }

        SkyboxPresetBuilder &diffuseIntensity(float intensity) {
            component_.diffuse_intensity = intensity;
            return *this;
        }

        SkyboxPresetBuilder &specularIntensity(float intensity) {
            component_.specular_intensity = intensity;
            return *this;
        }

        template<typename ComponentT>
        SkyboxPresetBuilder &with(ComponentT component) {
            builder_.with(std::move(component));
            return *this;
        }

        [[nodiscard]] scene::EntityPreset build() {
            builder_.with(std::move(component_));
            return builder_.build();
        }

      private:
        [[nodiscard]] static std::string skyboxFaceUri(std::string const &directory, char const *face_file) {
            return directory + "/" + face_file;
        }

        [[nodiscard]] static std::string trimDirectoryUri(std::string directory) {
            while (!directory.empty() && (directory.back() == '/' || directory.back() == '\\')) {
                directory.pop_back();
            }
            return directory;
        }

        [[nodiscard]] static SkyboxFaceSet skyboxFaceSetFromDirectory(std::string canonical_directory_uri) {
            using asset::texture::assetTextureAssetRef;
            using coordinate::TextureVOrigin;

            std::string const directory = trimDirectoryUri(std::move(canonical_directory_uri));
            return {
                .right  = assetTextureAssetRef(skyboxFaceUri(directory, "sky_right.jpg"), TextureVOrigin::Top),
                .left   = assetTextureAssetRef(skyboxFaceUri(directory, "sky_left.jpg"), TextureVOrigin::Top),
                .top    = assetTextureAssetRef(skyboxFaceUri(directory, "sky_top.jpg"), TextureVOrigin::Top),
                .bottom = assetTextureAssetRef(skyboxFaceUri(directory, "sky_bottom.jpg"), TextureVOrigin::Top),
                .front  = assetTextureAssetRef(skyboxFaceUri(directory, "sky_front.jpg"), TextureVOrigin::Top),
                .back   = assetTextureAssetRef(skyboxFaceUri(directory, "sky_back.jpg"), TextureVOrigin::Top),
            };
        }

        scene::EntityPresetBuilder builder_;
        SkyboxComponent            component_;
    };

    [[nodiscard]] inline SkyboxPresetBuilder skyboxPreset(std::string name = "Skybox") {
        return SkyboxPresetBuilder{std::move(name)};
    }

} // namespace delta::grfx::scene

#endif // DELTA_GRFX_FEATURE_SKYBOX_PRESET_HPP
