#ifndef DELTA_GRFX_RUNTIME_LAYER_HPP
#define DELTA_GRFX_RUNTIME_LAYER_HPP

namespace delta::grfx::runtime {

    class RuntimeFrame;
    class RuntimeAccess;

    class RuntimeLayer {
      public:
        RuntimeLayer()                                = default;
        RuntimeLayer(RuntimeLayer const &)            = delete;
        RuntimeLayer &operator=(RuntimeLayer const &) = delete;
        RuntimeLayer(RuntimeLayer &&)                 = delete;
        RuntimeLayer &operator=(RuntimeLayer &&)      = delete;
        virtual ~RuntimeLayer()                       = default;

        virtual bool onAttach(RuntimeAccess &runtime);
        virtual void onDetach(RuntimeAccess &runtime);
        virtual void onUpdate(RuntimeFrame &frame);
        virtual void onUi(RuntimeFrame &frame);
    };

} // namespace delta::grfx::runtime

#endif // DELTA_GRFX_RUNTIME_LAYER_HPP
