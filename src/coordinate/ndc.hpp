#ifndef DELTA_GRFX_COORDINATE_NDC_HPP
#define DELTA_GRFX_COORDINATE_NDC_HPP

namespace delta::grfx::coordinate {

    template<int Min, int Max>
    struct NdcDepthRange {
        static_assert(Min < Max);

        static constexpr int kMin = Min;
        static constexpr int kMax = Max;
    };

    enum class NdcYAxis {
        Up,
        Down,
    };

    template<class DepthRangeT, NdcYAxis YAxis>
    struct Ndc {
        using DepthRange = DepthRangeT;

        static constexpr NdcYAxis kYAxis = YAxis;
    };

    using OpenGLNdc   = Ndc<NdcDepthRange<-1, 1>, NdcYAxis::Up>;
    using Direct3DNdc = Ndc<NdcDepthRange<0, 1>, NdcYAxis::Up>;
    using VulkanNdc   = Ndc<NdcDepthRange<0, 1>, NdcYAxis::Down>;

} // namespace delta::grfx::coordinate

#endif // DELTA_GRFX_COORDINATE_NDC_HPP
