#include "core/logger.hpp"

#include <spdlog/spdlog.h>

#include <string_view>

namespace delta::grfx::core {

    void log(LogLevel level, std::string_view message) {
        switch (level) {
            case LogLevel::Trace:
                spdlog::trace("{}", message);
                break;
            case LogLevel::Debug:
                spdlog::debug("{}", message);
                break;
            case LogLevel::Info:
                spdlog::info("{}", message);
                break;
            case LogLevel::Warn:
                spdlog::warn("{}", message);
                break;
            case LogLevel::Error:
                spdlog::error("{}", message);
                break;
            case LogLevel::Critical:
                spdlog::critical("{}", message);
                break;
        }
    }

} // namespace delta::grfx::core
