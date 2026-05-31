include_guard(GLOBAL)

set(_DELTA_GRFX_THIRD_PARTY_DIR "${CMAKE_SOURCE_DIR}/third_party")
if(DEFINED DELTA_GRFX_THIRD_PARTY_DIR)
  set(_DELTA_GRFX_THIRD_PARTY_DIR "${DELTA_GRFX_THIRD_PARTY_DIR}")
endif()

set(_DELTA_GRFX_VOLK_SUBMODULE_INCLUDE_DIR "${_DELTA_GRFX_THIRD_PARTY_DIR}/volk")
set(_DELTA_GRFX_VOLK_SUBMODULE_SOURCE "${_DELTA_GRFX_THIRD_PARTY_DIR}/volk/volk.c")
set(_DELTA_GRFX_VULKAN_HEADERS_SUBMODULE_INCLUDE_DIR "${_DELTA_GRFX_THIRD_PARTY_DIR}/vulkan-headers/Include")

if(DELTA_GRFX_USE_THIRD_PARTY_SUBMODULES AND EXISTS "${_DELTA_GRFX_VOLK_SUBMODULE_INCLUDE_DIR}/volk.h")
  set(Volk_INCLUDE_DIR "${_DELTA_GRFX_VOLK_SUBMODULE_INCLUDE_DIR}")
  if(EXISTS "${_DELTA_GRFX_VOLK_SUBMODULE_SOURCE}")
    set(Volk_SOURCE_FILE "${_DELTA_GRFX_VOLK_SUBMODULE_SOURCE}")
  endif()
else()
  find_path(Volk_INCLUDE_DIR NAMES volk.h)
endif()

include(FindPackageHandleStandardArgs)
find_package_handle_standard_args(Volk DEFAULT_MSG Volk_INCLUDE_DIR)

if(Volk_FOUND AND NOT TARGET Volk::Volk)
  set(_DELTA_GRFX_VOLK_INCLUDE_DIRS "${Volk_INCLUDE_DIR}")
  if(DEFINED Vulkan_INCLUDE_DIR)
    list(APPEND _DELTA_GRFX_VOLK_INCLUDE_DIRS "${Vulkan_INCLUDE_DIR}")
  elseif(EXISTS "${_DELTA_GRFX_VULKAN_HEADERS_SUBMODULE_INCLUDE_DIR}/vulkan/vulkan.h")
    list(APPEND _DELTA_GRFX_VOLK_INCLUDE_DIRS "${_DELTA_GRFX_VULKAN_HEADERS_SUBMODULE_INCLUDE_DIR}")
  endif()

  if(Volk_SOURCE_FILE)
    enable_language(C)
    add_library(delta_grfx_dep_volk STATIC "${Volk_SOURCE_FILE}")
    target_include_directories(delta_grfx_dep_volk PUBLIC ${_DELTA_GRFX_VOLK_INCLUDE_DIRS})
    add_library(Volk::Volk ALIAS delta_grfx_dep_volk)
  else()
    add_library(Volk::Volk INTERFACE IMPORTED)
    set_target_properties(Volk::Volk PROPERTIES
      INTERFACE_INCLUDE_DIRECTORIES "${_DELTA_GRFX_VOLK_INCLUDE_DIRS}"
    )
  endif()
endif()
