#include "asset/model/model_diagnostic.hpp"

#include <doctest/doctest.h>

TEST_CASE("ModelDiagnostic is structured and targetable") {
    delta::grfx::asset::model::ModelDiagnostic diagnostic{
        .severity = delta::grfx::asset::model::ModelDiagnosticSeverity::Warning,
        .code     = delta::grfx::asset::model::ModelDiagnosticCode::MissingTangentForNormalMap,
        .target   = delta::grfx::asset::model::modelAddress("content://models/DamagedHelmet.glb#material[0]"),
        .message  = "Normal map requires tangent data.",
    };

    CHECK_FALSE(delta::grfx::asset::model::isFatal(diagnostic));
    CHECK(diagnostic.target.value == "content://models/DamagedHelmet.glb#material[0]");
    CHECK_FALSE(diagnostic.message.empty());
}
