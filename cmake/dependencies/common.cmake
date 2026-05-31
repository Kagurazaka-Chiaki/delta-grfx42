include_guard(GLOBAL)

option(
    DELTA_GRFX_USE_THIRD_PARTY_SUBMODULES
    "Prefer dependencies from third_party git submodules when supported by the dependency wrapper."
    ON
)

set(DELTA_GRFX_THIRD_PARTY_DIR "${PROJECT_SOURCE_DIR}/third_party" CACHE PATH "Third-party dependency root.")

function(delta_grfx_require_submodule name marker)
    if(DELTA_GRFX_USE_THIRD_PARTY_SUBMODULES AND NOT EXISTS "${DELTA_GRFX_THIRD_PARTY_DIR}/${marker}")
        message(FATAL_ERROR
            "Dependency ${name} is missing at ${DELTA_GRFX_THIRD_PARTY_DIR}/${marker}. "
            "Run: git submodule update --init --recursive")
    endif()
endfunction()
