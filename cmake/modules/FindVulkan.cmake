include_guard(GLOBAL)

set(_DELTA_GRFX_THIRD_PARTY_DIR "${CMAKE_SOURCE_DIR}/third_party")
if(DEFINED DELTA_GRFX_THIRD_PARTY_DIR)
  set(_DELTA_GRFX_THIRD_PARTY_DIR "${DELTA_GRFX_THIRD_PARTY_DIR}")
endif()

find_path(
  Vulkan_INCLUDE_DIR
  NAMES vulkan/vulkan.h
  HINTS
    "${_DELTA_GRFX_THIRD_PARTY_DIR}/vulkan-headers"
    ENV VULKAN_SDK
  PATH_SUFFIXES
    Include
    include
)

find_library(
  Vulkan_LIBRARY
  NAMES vulkan-1 vulkan
  HINTS
    ENV VULKAN_SDK
  PATH_SUFFIXES
    Lib
    Lib32
    lib
    bin
)

include(FindPackageHandleStandardArgs)
find_package_handle_standard_args(Vulkan DEFAULT_MSG Vulkan_INCLUDE_DIR Vulkan_LIBRARY)

if(Vulkan_FOUND)
  set(Vulkan_INCLUDE_DIRS "${Vulkan_INCLUDE_DIR}")
  set(Vulkan_LIBRARIES "${Vulkan_LIBRARY}")

  if(NOT TARGET Vulkan::Vulkan)
    add_library(Vulkan::Vulkan UNKNOWN IMPORTED)
    set_target_properties(Vulkan::Vulkan PROPERTIES
      IMPORTED_LOCATION "${Vulkan_LIBRARY}"
      INTERFACE_INCLUDE_DIRECTORIES "${Vulkan_INCLUDE_DIR}"
    )
  endif()
endif()
