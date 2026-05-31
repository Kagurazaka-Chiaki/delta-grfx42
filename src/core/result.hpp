#ifndef DELTA_GRFX_CORE_RESULT_HPP
#define DELTA_GRFX_CORE_RESULT_HPP

#include <expected>
#include <string>
#include <utility>

namespace delta::grfx::core {

    // core 默认错误码只描述跨模块通用失败；模块专属错误应通过 BasicError<CodeT> 自带领域枚举。
    enum class ErrorCode {
        Unknown,
        InvalidArgument,
        FileNotFound,
        IoError,
        ParseError,
        UnsupportedFormat,
        UnsupportedOperation,
        RuntimeError,
    };

    // BasicError 是显式错误通道的最小 payload：领域错误码 + 面向日志/诊断的人类可读信息。
    template<typename CodeT>
    struct BasicError {
        CodeT       code = CodeT{};
        std::string message;
    };

    using Error = BasicError<ErrorCode>;

    // Result / Status 保持 std::expected 兼容；core 只提供更清晰的 success / ok / fail 语义 helper。
    template<typename T, typename CodeT = ErrorCode>
    using BasicResult = std::expected<T, BasicError<CodeT>>;

    template<typename CodeT = ErrorCode>
    using BasicStatus = std::expected<void, BasicError<CodeT>>;

    template<typename T>
    using Result = BasicResult<T, ErrorCode>;

    using Status = BasicStatus<ErrorCode>;

    template<typename CodeT = ErrorCode>
    [[nodiscard]] constexpr BasicStatus<CodeT> success() noexcept {
        return {};
    }

    template<typename T, typename ErrorT>
    [[nodiscard]] constexpr bool ok(std::expected<T, ErrorT> const &value) noexcept {
        return value.has_value();
    }

    template<typename CodeT>
    [[nodiscard]] inline std::unexpected<BasicError<CodeT>> fail(BasicError<CodeT> error) {
        return std::unexpected<BasicError<CodeT>>{std::move(error)};
    }

    template<typename CodeT>
    [[nodiscard]] inline std::unexpected<BasicError<CodeT>> fail(CodeT code, std::string message) {
        return fail(BasicError<CodeT>{
            .code    = code,
            .message = std::move(message),
        });
    }

} // namespace delta::grfx::core

#endif // DELTA_GRFX_CORE_RESULT_HPP
