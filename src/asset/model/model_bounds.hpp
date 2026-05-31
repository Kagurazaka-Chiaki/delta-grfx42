#ifndef DELTA_GRFX_ASSET_MODEL_MODEL_BOUNDS_HPP
#define DELTA_GRFX_ASSET_MODEL_MODEL_BOUNDS_HPP

#include "asset/mesh/static_mesh_asset.hpp"
#include "asset/model/model_product.hpp"
#include "math/vector.hpp"
#include "math/vector/vec_ops.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <span>

namespace delta::grfx::asset::model {

    [[nodiscard]] inline bool isFiniteStaticMeshBounds(asset::mesh::StaticMeshBounds const &bounds) noexcept {
        return std::isfinite(bounds.minimum.x) && std::isfinite(bounds.minimum.y) &&
               std::isfinite(bounds.minimum.z) && std::isfinite(bounds.maximum.x) &&
               std::isfinite(bounds.maximum.y) && std::isfinite(bounds.maximum.z);
    }

    inline void includeInStaticMeshBounds(
        asset::mesh::StaticMeshBounds       &bounds,
        asset::mesh::StaticMeshBounds const &other
    ) noexcept {
        bounds.minimum.x = std::min(bounds.minimum.x, other.minimum.x);
        bounds.minimum.y = std::min(bounds.minimum.y, other.minimum.y);
        bounds.minimum.z = std::min(bounds.minimum.z, other.minimum.z);
        bounds.maximum.x = std::max(bounds.maximum.x, other.maximum.x);
        bounds.maximum.y = std::max(bounds.maximum.y, other.maximum.y);
        bounds.maximum.z = std::max(bounds.maximum.z, other.maximum.z);
    }

    [[nodiscard]] inline std::optional<asset::mesh::StaticMeshBounds> staticMeshProductBounds(
        std::span<StaticMeshProduct const> products
    ) noexcept {
        std::optional<asset::mesh::StaticMeshBounds> bounds;
        for (StaticMeshProduct const &product: products) {
            asset::mesh::StaticMeshBounds const &product_bounds = product.asset.bounds;
            if (!product_bounds.isValid() || !isFiniteStaticMeshBounds(product_bounds)) {
                continue;
            }

            if (!bounds.has_value()) {
                bounds = product_bounds;
                continue;
            }
            includeInStaticMeshBounds(*bounds, product_bounds);
        }

        return bounds;
    }

    [[nodiscard]] inline std::optional<asset::mesh::StaticMeshBounds> modelCookProductBounds(
        ModelCookProducts const &products
    ) noexcept {
        return staticMeshProductBounds(std::span<StaticMeshProduct const>{products.static_meshes});
    }

    [[nodiscard]] inline math::Vec3 staticMeshBoundsCenter(asset::mesh::StaticMeshBounds const &bounds) noexcept {
        return (bounds.minimum + bounds.maximum) * math::Scalar{0.5F};
    }

    [[nodiscard]] inline std::array<math::Vec3, 8> staticMeshBoundsCorners(
        asset::mesh::StaticMeshBounds const &bounds
    ) noexcept {
        math::Vec3 const min = bounds.minimum;
        math::Vec3 const max = bounds.maximum;
        return {
            math::Vec3{min.x, min.y, min.z},
            math::Vec3{max.x, min.y, min.z},
            math::Vec3{min.x, max.y, min.z},
            math::Vec3{max.x, max.y, min.z},
            math::Vec3{min.x, min.y, max.z},
            math::Vec3{max.x, min.y, max.z},
            math::Vec3{min.x, max.y, max.z},
            math::Vec3{max.x, max.y, max.z},
        };
    }

    [[nodiscard]] inline math::Scalar staticMeshBoundsRadius(
        asset::mesh::StaticMeshBounds const &bounds,
        math::Vec3                           center
    ) noexcept {
        if (!bounds.isValid() || !isFiniteStaticMeshBounds(bounds)) {
            return math::Scalar{0};
        }

        math::Scalar radius = 0.0F;
        for (math::Vec3 const corner: staticMeshBoundsCorners(bounds)) {
            radius = std::max(radius, math::length(corner - center));
        }
        return radius;
    }

} // namespace delta::grfx::asset::model

#endif // DELTA_GRFX_ASSET_MODEL_MODEL_BOUNDS_HPP
