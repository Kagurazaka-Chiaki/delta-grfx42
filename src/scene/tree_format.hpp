#ifndef DELTA_GRFX_SCENE_TREE_FORMAT_HPP
#define DELTA_GRFX_SCENE_TREE_FORMAT_HPP

#include <string>
#include <vector>

namespace delta::grfx::scene {

    class World;

    [[nodiscard]] std::vector<std::string> formatSceneTree(World const &world);

} // namespace delta::grfx::scene

#endif // DELTA_GRFX_SCENE_TREE_FORMAT_HPP
