#include "asset/model/model_asset_builder.hpp"
#include "asset/model/model_fact_graph.hpp"
#include "asset/source/asset_source_id.hpp"

#include <doctest/doctest.h>

TEST_CASE("ModelFactGraph can cook a minimal ModelAsset product") {
    delta::grfx::asset::model::ModelFactGraph graph{};
    graph.source        = delta::grfx::asset::source::assetSourceId("content://models/Box.glb");
    graph.default_scene = 0U;
    graph.scenes.push_back(delta::grfx::asset::model::ModelSceneFact{
        .address    = delta::grfx::asset::model::modelAddress("content://models/Box.glb#scene[0]"),
        .root_nodes = {0U},
    });
    graph.nodes.push_back(delta::grfx::asset::model::ModelNodeFact{
        .address = delta::grfx::asset::model::modelAddress("content://models/Box.glb#node[0]"),
        .mesh    = 0U,
    });

    delta::grfx::asset::model::ModelAsset const product = delta::grfx::asset::model::buildModelAsset(graph);

    CHECK(delta::grfx::asset::model::isValid(product));
    CHECK(product.scenes.size() == 1U);
    CHECK(product.nodes.size() == 1U);
}
