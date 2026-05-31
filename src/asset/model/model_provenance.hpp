#ifndef DELTA_GRFX_ASSET_MODEL_MODEL_PROVENANCE_HPP
#define DELTA_GRFX_ASSET_MODEL_MODEL_PROVENANCE_HPP

#include "asset/model/model_address.hpp"
#include "asset/source/source_range.hpp"

#include <string>

namespace delta::grfx::asset::model {

    // ModelProvenance 让 fact/product/render item 能反查 source path 和 import pass。
    struct ModelProvenance {
        ModelAddress               target;
        asset::source::SourceRange source_range;
        std::string                source_path;
        std::string                import_pass;
    };

} // namespace delta::grfx::asset::model

#endif // DELTA_GRFX_ASSET_MODEL_MODEL_PROVENANCE_HPP
