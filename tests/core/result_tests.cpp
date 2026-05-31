#include "core/result.hpp"

#include <doctest/doctest.h>

#include <string>

namespace delta::grfx::core {
    namespace {

        enum class TestErrorCode {
            Unknown,
            BadValue,
        };

        TEST_CASE("core Result stores successful values") {
            Result<int> const result = 42;

            CHECK(ok(result));
            if (!ok(result)) {
                return;
            }
            CHECK(*result == 42);
        }

        TEST_CASE("core Status stores success") {
            Status const status{};

            CHECK(ok(status));
        }

        TEST_CASE("core success creates successful statuses") {
            Status const                     status        = success();
            BasicStatus<TestErrorCode> const domain_status = success<TestErrorCode>();

            CHECK(ok(status));
            CHECK(ok(domain_status));
        }

        TEST_CASE("core ok reports expected success state") {
            Result<int> const success = 42;
            Result<int> const failure = fail(ErrorCode::InvalidArgument, "bad input");
            Status const      status{};

            CHECK(ok(success));
            CHECK_FALSE(ok(failure));
            CHECK(ok(status));
        }

        TEST_CASE("core fail creates expected errors") {
            Result<std::string> const result = fail(ErrorCode::InvalidArgument, "bad input");

            CHECK_FALSE(ok(result));
            if (ok(result)) {
                return;
            }
            CHECK(result.error().code == ErrorCode::InvalidArgument);
            CHECK(result.error().message == "bad input");
        }

        TEST_CASE("core BasicResult supports custom error codes") {
            BasicResult<int, TestErrorCode> const result = 7;

            CHECK(ok(result));
            if (!ok(result)) {
                return;
            }
            CHECK(*result == 7);
        }

        TEST_CASE("core BasicStatus supports custom error codes") {
            BasicStatus<TestErrorCode> const status{};

            CHECK(ok(status));
        }

        TEST_CASE("core fail creates custom expected errors from code") {
            BasicResult<int, TestErrorCode> const result = fail(TestErrorCode::BadValue, "bad custom value");

            CHECK_FALSE(ok(result));
            if (ok(result)) {
                return;
            }
            CHECK(result.error().code == TestErrorCode::BadValue);
            CHECK(result.error().message == "bad custom value");
        }

        TEST_CASE("core fail creates custom expected errors from object") {
            BasicError<TestErrorCode> const error{
                .code    = TestErrorCode::BadValue,
                .message = "bad object",
            };
            BasicStatus<TestErrorCode> const status = fail(error);

            CHECK_FALSE(ok(status));
            if (ok(status)) {
                return;
            }
            CHECK(status.error().code == TestErrorCode::BadValue);
            CHECK(status.error().message == "bad object");
        }

    } // namespace
} // namespace delta::grfx::core
