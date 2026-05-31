include_guard(GLOBAL)

find_package(spdlog CONFIG REQUIRED)
set(DELTA_GRFX_SPDLOG_TARGET spdlog::spdlog)

message(STATUS "Dependency spdlog: package -> ${spdlog_DIR}")
