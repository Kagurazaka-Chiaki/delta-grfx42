#include "runtime/layer.hpp"

namespace delta::grfx::runtime {

    bool RuntimeLayer::onAttach(RuntimeAccess &) {
        return true;
    }

    void RuntimeLayer::onDetach(RuntimeAccess &) {
    }

    void RuntimeLayer::onUpdate(RuntimeFrame &) {
    }

    void RuntimeLayer::onUi(RuntimeFrame &) {
    }

} // namespace delta::grfx::runtime
