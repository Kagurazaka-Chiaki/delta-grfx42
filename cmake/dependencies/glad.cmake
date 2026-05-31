include_guard(GLOBAL)

if(EXISTS "${DELTA_GRFX_THIRD_PARTY_DIR}/glad/include/glad/glad.h"
    AND EXISTS "${DELTA_GRFX_THIRD_PARTY_DIR}/glad/src/glad.c")
    if(NOT TARGET delta_grfx_dep_glad)
        add_library(delta_grfx_dep_glad STATIC
            "${DELTA_GRFX_THIRD_PARTY_DIR}/glad/src/glad.c"
        )
        set_source_files_properties(
            "${DELTA_GRFX_THIRD_PARTY_DIR}/glad/src/glad.c"
            PROPERTIES
            LANGUAGE C
        )
        target_include_directories(delta_grfx_dep_glad PUBLIC
            $<BUILD_INTERFACE:${DELTA_GRFX_THIRD_PARTY_DIR}/glad/include>
            $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}/third_party/glad/include>
        )
    endif()
    set(DELTA_GRFX_GLAD_TARGET delta_grfx_dep_glad)
    message(STATUS "Dependency glad: local -> ${DELTA_GRFX_THIRD_PARTY_DIR}/glad")
else()
    find_package(glad CONFIG REQUIRED)
    if(TARGET glad::glad)
        set(DELTA_GRFX_GLAD_TARGET glad::glad)
    else()
        set(DELTA_GRFX_GLAD_TARGET glad)
    endif()
    message(STATUS "Dependency glad: package")
endif()
