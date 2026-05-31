#include "scene/tree_format.hpp"

#include "scene/entity.hpp"
#include "scene/entity_ref.hpp"
#include "scene/hierarchy.hpp"
#include "scene/world.hpp"

#include <cstddef>
#include <string>
#include <vector>

namespace delta::grfx::scene {
    namespace {

        void appendNode(
            World const              &world,
            SceneTreeSnapshot const  &snapshot,
            EntityId                  entity,
            std::size_t               depth,
            std::vector<std::string> &lines
        ) {
            auto const found = snapshot.nodes.find(entity);
            if (found == snapshot.nodes.end()) {
                return;
            }

            lines.push_back(std::string(depth * 2U, ' ') + "- " + entityRefLabel(world, entity));
            for (EntityId const child: found->second.children) {
                appendNode(world, snapshot, child, depth + 1U, lines);
            }
        }

    } // namespace

    std::vector<std::string> formatSceneTree(World const &world) {
        SceneTreeSnapshot const snapshot = buildSceneTreeSnapshot(world);

        std::vector<std::string> lines;
        lines.push_back("Scene");
        for (EntityId const root: snapshot.roots) {
            appendNode(world, snapshot, root, 1U, lines);
        }
        return lines;
    }

} // namespace delta::grfx::scene
