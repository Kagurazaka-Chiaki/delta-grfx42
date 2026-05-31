add_library(delta_grfx_core STATIC
    logger.cpp
    subprocess.cpp
)

delta_grfx_use_common(delta_grfx_core PUBLIC)

target_link_libraries(delta_grfx_core PRIVATE
    ${DELTA_GRFX_SPDLOG_TARGET}
)

target_sources(delta_grfx_core PUBLIC
    FILE_SET HEADERS
    BASE_DIRS "${PROJECT_SOURCE_DIR}/src"
    FILES
        float16.hpp
        hash.hpp
        logger.hpp
        reflection.hpp
        result.hpp
        subprocess.hpp
        type_id.hpp
        types.hpp
)
