#ifndef DELTA_GRFX_ASSET_MESH_OBJ_IMPORTER_HPP
#define DELTA_GRFX_ASSET_MESH_OBJ_IMPORTER_HPP

#include "asset/mesh/import_result.hpp"
#include "asset/mesh/import_transform.hpp"

#include <filesystem>
#include <string>

namespace delta::grfx::asset::mesh {

    struct ObjStaticMeshImportOptions {
        StaticMeshImportTransform transform = staticMeshImportTransform(
            coordinate::WorldSpaceId::DefaultWorld,
            coordinate::WorldSpaceId::DefaultWorld
        );
        std::string source_canonical_uri = {};
    };

    [[nodiscard]] StaticMeshImportResult importObjStaticMesh(
        std::filesystem::path const &path,
        ObjStaticMeshImportOptions   options = {}
    );

} // namespace delta::grfx::asset::mesh

#endif // DELTA_GRFX_ASSET_MESH_OBJ_IMPORTER_HPP
