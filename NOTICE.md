# NOTICE

This repository is public for portfolio, review, and reference purposes only.
It is not open source and does not grant an OSI-approved open-source license.
See `LICENSE.md` for the repository license terms.

## Third-Party Dependencies

Third-party dependencies and submodules remain governed by their own licenses.
Their notices and license files should be reviewed in their respective directories:

- `third_party/doctest`
- `third_party/glad`
- `third_party/glfw3`
- `third_party/glm`
- `third_party/imgui`
- `third_party/json`
- `third_party/stb`
- `third_party/tinygltf`
- `third_party/tinyobjloader`
- `third_party/vma`
- `third_party/volk`
- `third_party/vulkan-headers`
- `tools/iota-arch01`

The project license in `LICENSE.md` does not override or relicense any third-party
dependency, submodule, external tool, or generated artifact.

## Assets

The repository includes sample assets for renderer development, loading tests,
and visual demos. The project license in `LICENSE.md` does not override or
relicense these assets. Each asset remains governed by its original source and
license terms.

### Khronos glTF Sample Assets

Assets under `content/models/`, `content/textures/`, and demo content may include
materials from:

- KhronosGroup/glTF-Sample-Assets: https://github.com/KhronosGroup/glTF-Sample-Assets
- KhronosGroup/glTF-Sample-Environments: https://github.com/KhronosGroup/glTF-Sample-Environments

The Khronos sample asset collection records per-model license and credit
information in its generated lists and model-level README files. The sample
environment repository records the environment/panorama sources used by the
official glTF Sample Viewer. When reusing individual assets from those
collections, consult the upstream asset-specific license and credit information.

### UNSW Computer Graphics Skybox

Skybox cube-map images under `content/skybox/` and
`demos/minimal/content/skybox/` are sourced from UNSW computer graphics course
material and are included here as sample educational/demo assets. These files
are not relicensed by this repository.

### Font Assets

`content/fonts/LXGWWenKaiMono-Regular.ttf` is LXGW WenKai Mono and is distributed
under the SIL Open Font License 1.1. The font remains governed by its upstream
license.

## Project-Owned Source Assets

Shader source files, material descriptions, CMake files, C++ source files, tests,
and documentation authored for this repository are covered by `LICENSE.md` unless
otherwise stated in the file itself.
