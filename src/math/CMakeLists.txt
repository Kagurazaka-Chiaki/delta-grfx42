add_library(delta_grfx_math INTERFACE)

delta_grfx_use_common(delta_grfx_math INTERFACE)

target_sources(delta_grfx_math INTERFACE
    FILE_SET HEADERS
    BASE_DIRS "${PROJECT_SOURCE_DIR}/src"
    FILES
        axis.hpp
        complex.hpp
        complex/complex.hpp
        linalg.hpp
        linalg/householder.hpp
        linalg/polar.hpp
        linalg/rank.hpp
        linalg/svd.hpp
        linalg/svd/detail.hpp
        linalg/svd/generic.hpp
        linalg/svd/jacobi.hpp
        linalg/svd/mat2x2.hpp
        linalg/svd/mat3x3.hpp
        linalg/svd/mat4x4.hpp
        linalg/svd/ops.hpp
        linalg/svd/types.hpp
        lie.hpp
        lie/se3.hpp
        lie/so3.hpp
        matrix.hpp
        matrix/concepts.hpp
        matrix/mat.hpp
        matrix/mat2x2.hpp
        matrix/mat2x2_ops.hpp
        matrix/mat2x3.hpp
        matrix/mat2x4.hpp
        matrix/mat3x2.hpp
        matrix/mat3x3.hpp
        matrix/mat3x3_ops.hpp
        matrix/mat3x4.hpp
        matrix/mat4x2.hpp
        matrix/mat4x3.hpp
        matrix/mat4x4.hpp
        matrix/mat4x4_ops.hpp
        matrix/mat_ops_detail.hpp
        matrix/mat_ops.hpp
        quaternion.hpp
        quaternion/quat.hpp
        reflection.hpp
        scalar/concepts.hpp
        scalar/scalar.hpp
        scalar.hpp
        transform.hpp
        transform/affine.hpp
        transform/trs.hpp
        vector.hpp
        vector/concepts.hpp
        vector/vec_ops.hpp
        vector/vec.hpp
        vector/vec2.hpp
        vector/vec3.hpp
        vector/vec3_ops.hpp
        vector/vec4.hpp
)
