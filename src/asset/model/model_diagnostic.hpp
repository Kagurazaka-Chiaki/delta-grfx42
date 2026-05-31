#ifndef DELTA_GRFX_ASSET_MODEL_MODEL_DIAGNOSTIC_HPP
#define DELTA_GRFX_ASSET_MODEL_MODEL_DIAGNOSTIC_HPP

#include "asset/model/model_address.hpp"

#include <string>
#include <vector>

namespace delta::grfx::asset::model {

    enum class ModelDiagnosticSeverity {
        Info,
        Warning,
        Error,
        Fatal,
    };

    enum class ModelDiagnosticCode {
        None,
        LoadFailed,
        UnsupportedPrimitiveMode,
        UnsupportedAccessorType,
        InvalidAccessorReference,
        InvalidMaterialReference,
        MissingNormalAttribute,
        MissingTangentForNormalMap,
        TextureImageMissing,
        NodeTransformUsesMatrix,
    };

    struct ModelPatchSuggestion {
        ModelAddress target;
        std::string  operation;
        std::string  value;
        std::string  reason;
    };

    // ModelDiagnostic 是可定位、可解释、可修复的导入诊断，不只是 error string。
    struct ModelDiagnostic {
        ModelDiagnosticSeverity           severity = ModelDiagnosticSeverity::Info;
        ModelDiagnosticCode               code     = ModelDiagnosticCode::None;
        ModelAddress                      target;
        std::string                       message;
        std::vector<ModelPatchSuggestion> suggested_fixes;
    };

    [[nodiscard]] inline bool isFatal(ModelDiagnostic const &diagnostic) noexcept {
        return diagnostic.severity == ModelDiagnosticSeverity::Fatal;
    }

} // namespace delta::grfx::asset::model

#endif // DELTA_GRFX_ASSET_MODEL_MODEL_DIAGNOSTIC_HPP
