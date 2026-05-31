#ifndef DELTA_GRFX_ASSET_MODEL_MODEL_PATCH_HPP
#define DELTA_GRFX_ASSET_MODEL_MODEL_PATCH_HPP

#include "asset/model/model_address.hpp"

#include <string>

namespace delta::grfx::asset::model {

    enum class ModelPatchOp {
        Set,
        Add,
        Remove,
        Replace,
    };

    // ModelPatch 是 AI/editor 对模型语义的 command 形态，后续可记录 undo/diff/audit。
    struct ModelPatch {
        ModelAddress target;
        ModelPatchOp op = ModelPatchOp::Set;
        std::string  value_json;
        std::string  reason;
    };

} // namespace delta::grfx::asset::model

#endif // DELTA_GRFX_ASSET_MODEL_MODEL_PATCH_HPP
