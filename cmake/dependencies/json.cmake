include_guard(GLOBAL)

set(DELTA_GRFX_JSON_MODE "nlohmann" CACHE STRING "JSON implementation mode.")
set_property(CACHE DELTA_GRFX_JSON_MODE PROPERTY STRINGS "nlohmann")

if(NOT DELTA_GRFX_JSON_MODE STREQUAL "nlohmann")
    message(FATAL_ERROR "Unsupported DELTA_GRFX_JSON_MODE '${DELTA_GRFX_JSON_MODE}'. Supported mode: nlohmann.")
endif()

if(DELTA_GRFX_USE_THIRD_PARTY_SUBMODULES AND EXISTS "${DELTA_GRFX_THIRD_PARTY_DIR}/json/single_include/nlohmann/json.hpp")
    if(NOT TARGET delta_grfx_dep_nlohmann_json)
        add_library(delta_grfx_dep_nlohmann_json INTERFACE)
        target_include_directories(delta_grfx_dep_nlohmann_json INTERFACE
            $<BUILD_INTERFACE:${DELTA_GRFX_THIRD_PARTY_DIR}/json/single_include>
            $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}/third_party/json/single_include>
        )
    endif()
    set(DELTA_GRFX_NLOHMANN_JSON_TARGET delta_grfx_dep_nlohmann_json)
    set(DELTA_GRFX_JSON_TARGET ${DELTA_GRFX_NLOHMANN_JSON_TARGET})
    message(STATUS "Dependency json: mode=nlohmann submodule -> ${DELTA_GRFX_THIRD_PARTY_DIR}/json")
else()
    find_path(DELTA_GRFX_NLOHMANN_JSON_INCLUDE_DIR nlohmann/json.hpp REQUIRED)
    if(NOT TARGET delta_grfx_dep_nlohmann_json)
        add_library(delta_grfx_dep_nlohmann_json INTERFACE)
        target_include_directories(delta_grfx_dep_nlohmann_json INTERFACE
            $<BUILD_INTERFACE:${DELTA_GRFX_NLOHMANN_JSON_INCLUDE_DIR}>
            $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}/third_party/nlohmann_json>
        )
    endif()
    set(DELTA_GRFX_NLOHMANN_JSON_TARGET delta_grfx_dep_nlohmann_json)
    set(DELTA_GRFX_JSON_TARGET ${DELTA_GRFX_NLOHMANN_JSON_TARGET})
    message(STATUS "Dependency json: mode=nlohmann include -> ${DELTA_GRFX_NLOHMANN_JSON_INCLUDE_DIR}")
endif()
