#ifndef DELTA_GRFX_ASSET_IMPORT_RESULT_HPP
#define DELTA_GRFX_ASSET_IMPORT_RESULT_HPP

#include "core/result.hpp"

namespace delta::grfx::asset {

    template<typename AssetT>
    using ImportResult = core::Result<AssetT>;

} // namespace delta::grfx::asset

#endif // DELTA_GRFX_ASSET_IMPORT_RESULT_HPP
