include_guard(GLOBAL)

find_package(Vulkan REQUIRED)
find_package(Volk REQUIRED)
find_package(VMA REQUIRED)

set(DELTA_GRFX_VULKAN_TARGET Vulkan::Vulkan)
set(DELTA_GRFX_VOLK_TARGET Volk::Volk)
set(DELTA_GRFX_VMA_TARGET VMA::VMA)

message(STATUS "Dependency Vulkan: include -> ${Vulkan_INCLUDE_DIR}")
message(STATUS "Dependency Volk: include -> ${Volk_INCLUDE_DIR}")
message(STATUS "Dependency VMA: include -> ${VMA_INCLUDE_DIR}")
