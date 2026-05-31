include_guard(GLOBAL)

set(DELTA_GRFX_SLANG_ROOT "" CACHE PATH "Root directory of a Slang SDK installation.")

if(DELTA_GRFX_SLANG_ROOT)
    set(delta_grfx_slang_root_hint "${DELTA_GRFX_SLANG_ROOT}")
elseif(DEFINED ENV{DELTA_GRFX_SLANG_ROOT})
    set(delta_grfx_slang_root_hint "$ENV{DELTA_GRFX_SLANG_ROOT}")
elseif(DEFINED ENV{VULKAN_SDK})
    set(delta_grfx_slang_root_hint "$ENV{VULKAN_SDK}")
else()
    set(delta_grfx_slang_root_hint "")
endif()

find_path(DELTA_GRFX_SLANG_INCLUDE_DIR
    NAMES slang/slang.h
    HINTS
        "${delta_grfx_slang_root_hint}/Include"
        "${delta_grfx_slang_root_hint}/include"
    REQUIRED
)

find_library(DELTA_GRFX_SLANG_LIBRARY
    NAMES slang
    HINTS
        "${delta_grfx_slang_root_hint}/Lib"
        "${delta_grfx_slang_root_hint}/lib"
    REQUIRED
)

if(WIN32)
    find_file(DELTA_GRFX_SLANG_RUNTIME_LIBRARY
        NAMES slang.dll
        HINTS
            "${delta_grfx_slang_root_hint}/Bin"
            "${delta_grfx_slang_root_hint}/bin"
        REQUIRED
    )
else()
    find_file(DELTA_GRFX_SLANG_RUNTIME_LIBRARY
        NAMES libslang.so libslang.dylib
        HINTS
            "${delta_grfx_slang_root_hint}/lib"
            "${delta_grfx_slang_root_hint}/bin"
        REQUIRED
    )
endif()

if(NOT TARGET delta_grfx_dep_slang)
    add_library(delta_grfx_dep_slang SHARED IMPORTED GLOBAL)
    target_include_directories(delta_grfx_dep_slang INTERFACE
        $<BUILD_INTERFACE:${DELTA_GRFX_SLANG_INCLUDE_DIR}>
    )

    if(WIN32)
        set_target_properties(delta_grfx_dep_slang PROPERTIES
            IMPORTED_IMPLIB "${DELTA_GRFX_SLANG_LIBRARY}"
            IMPORTED_LOCATION "${DELTA_GRFX_SLANG_RUNTIME_LIBRARY}"
        )
    else()
        set_target_properties(delta_grfx_dep_slang PROPERTIES
            IMPORTED_LOCATION "${DELTA_GRFX_SLANG_LIBRARY}"
        )
    endif()
endif()

set(DELTA_GRFX_SLANG_TARGET delta_grfx_dep_slang)

function(delta_grfx_copy_slang_runtime target)
    if(NOT TARGET ${target})
        message(FATAL_ERROR "delta_grfx_copy_slang_runtime requires an existing target: ${target}.")
    endif()

    add_custom_command(TARGET ${target} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${DELTA_GRFX_SLANG_RUNTIME_LIBRARY}"
            "$<TARGET_FILE_DIR:${target}>"
        COMMENT "Copying Slang runtime for ${target}"
        VERBATIM
    )
endfunction()

message(STATUS "Dependency Slang: include -> ${DELTA_GRFX_SLANG_INCLUDE_DIR}")
message(STATUS "Dependency Slang: library -> ${DELTA_GRFX_SLANG_LIBRARY}")
message(STATUS "Dependency Slang: runtime -> ${DELTA_GRFX_SLANG_RUNTIME_LIBRARY}")
