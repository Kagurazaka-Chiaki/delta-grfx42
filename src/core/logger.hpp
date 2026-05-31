#ifndef DELTA_GRFX_CORE_LOGGER_HPP
#define DELTA_GRFX_CORE_LOGGER_HPP

#include <format>
#include <string_view>
#include <utility>

namespace delta::grfx::core {

    enum class LogLevel {
        Trace,
        Debug,
        Info,
        Warn,
        Error,
        Critical,
    };

    void log(LogLevel level, std::string_view message);

    template<class... Args>
    void log(LogLevel level, std::format_string<Args...> format, Args &&...args) {
        log(level, std::format(format, std::forward<Args>(args)...));
    }

} // namespace delta::grfx::core

#define DELTA_GRFX_LOG_TRACE(...)    ::delta::grfx::core::log(::delta::grfx::core::LogLevel::Trace, __VA_ARGS__)
#define DELTA_GRFX_LOG_DEBUG(...)    ::delta::grfx::core::log(::delta::grfx::core::LogLevel::Debug, __VA_ARGS__)
#define DELTA_GRFX_LOG_INFO(...)     ::delta::grfx::core::log(::delta::grfx::core::LogLevel::Info, __VA_ARGS__)
#define DELTA_GRFX_LOG_WARN(...)     ::delta::grfx::core::log(::delta::grfx::core::LogLevel::Warn, __VA_ARGS__)
#define DELTA_GRFX_LOG_ERROR(...)    ::delta::grfx::core::log(::delta::grfx::core::LogLevel::Error, __VA_ARGS__)
#define DELTA_GRFX_LOG_CRITICAL(...) ::delta::grfx::core::log(::delta::grfx::core::LogLevel::Critical, __VA_ARGS__)

#endif // DELTA_GRFX_CORE_LOGGER_HPP
