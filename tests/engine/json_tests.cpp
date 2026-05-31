#include "core/result.hpp"

#include <doctest/doctest.h>

#include <filesystem>
#include <string>
#include <system_error>

#include "io/json.hpp"
#include "io/json/math_json.hpp"

namespace delta::grfx {
    namespace {

        [[nodiscard]] std::filesystem::path testRoot() {
            return std::filesystem::temp_directory_path() / "delta_grfx_json_tests";
        }

        TEST_CASE("JsonReader reports invalid JSON as parse error") {
            core::Result<io::json::JsonReader> const reader = io::json::JsonReader::parseObject("{", "Test");

            CHECK_FALSE(core::ok(reader));
            if (!core::ok(reader)) {
                CHECK(reader.error().code == core::ErrorCode::ParseError);
            }
        }

        TEST_CASE("JsonWriter escapes strings and paths") {
            std::filesystem::path const path = testRoot() / "escaped" / "metadata.json";
            std::error_code             error_code;
            std::filesystem::remove_all(testRoot(), error_code);

            io::json::JsonWriter writer = io::json::JsonWriter::object();
            writer.setString("name", "quote\"slash\\line\nend");
            writer.setPath("path", std::filesystem::path{"build/goal/frame \"quoted\".png"});

            core::Status const write_status = writer.writeFile(path);
            CHECK(core::ok(write_status));

            core::Result<io::json::JsonReader> const reader = io::json::JsonReader::parseObjectFile(path, "Test");
            CHECK(core::ok(reader));
            if (!core::ok(reader)) {
                return;
            }

            std::string name;
            CHECK(core::ok(reader->root().requiredString("name", name)));
            CHECK(name == "quote\"slash\\line\nend");

            std::filesystem::remove_all(testRoot(), error_code);
        }

        TEST_CASE("JsonWriter reports write failures") {
            std::error_code error_code;
            std::filesystem::remove_all(testRoot(), error_code);
            std::filesystem::create_directories(testRoot(), error_code);

            io::json::JsonWriter writer = io::json::JsonWriter::object();
            writer.setString("name", "invalid target");

            core::Status const status = writer.writeFile(testRoot());
            CHECK_FALSE(core::ok(status));
            if (!core::ok(status)) {
                CHECK(status.error().code == core::ErrorCode::IoError);
            }

            std::filesystem::remove_all(testRoot(), error_code);
        }

        TEST_CASE("math JSON helpers read and write vectors") {
            io::json::Value const vec2_json = io::json::vec2Json(math::Vec2{1.0F, 2.0F});
            io::json::Value const vec3_json = io::json::vec3Json(math::Vec3{3.0F, 4.0F, 5.0F});
            io::json::Value const vec4_json = io::json::vec4Json(math::Vec4{6.0F, 7.0F, 8.0F, 9.0F});

            math::Vec2 vec2{};
            math::Vec3 vec3{};
            math::Vec4 vec4{};
            CHECK(core::ok(io::json::readVec2(vec2_json, "vec2", vec2)));
            CHECK(core::ok(io::json::readVec3(vec3_json, "vec3", vec3)));
            CHECK(core::ok(io::json::readVec4(vec4_json, "vec4", vec4)));

            CHECK(vec2 == math::Vec2{1.0F, 2.0F});
            CHECK(vec3 == math::Vec3{3.0F, 4.0F, 5.0F});
            CHECK(vec4 == math::Vec4{6.0F, 7.0F, 8.0F, 9.0F});

            math::Vec3 invalid{};
            CHECK_FALSE(core::ok(io::json::readVec3(io::json::Value::array({1.0F, 2.0F}), "invalid", invalid)));
        }

        TEST_CASE("JsonObjectView helpers read optional paths and positive integers") {
            io::json::Value value = io::json::Value::object();
            value["path"]         = "build/goal/frame.png";
            value["positive"]     = 3;
            value["zero"]         = 0;

            io::json::JsonObjectView view{value, "root"};

            std::filesystem::path path;
            CHECK(core::ok(view.optionalPath("path", path)));
            CHECK(path.generic_string() == "build/goal/frame.png");

            int positive = 0;
            CHECK(core::ok(view.requiredPositiveInt("positive", positive)));
            CHECK(positive == 3);

            int zero = 1;
            CHECK_FALSE(core::ok(view.requiredPositiveInt("zero", zero)));
        }

        TEST_CASE("math JSON optional vector helpers preserve defaults and report field paths") {
            io::json::Value value = io::json::Value::object();
            value["color"]        = io::json::vec3Json(math::Vec3{0.25F, 0.5F, 0.75F});
            value["bad"]          = io::json::Value::array({1.0F, 2.0F});

            io::json::JsonObjectView view{value, "component"};

            math::Vec3 missing{1.0F, 2.0F, 3.0F};
            CHECK(core::ok(io::json::optionalVec3(view, "missing", missing)));
            CHECK(missing == math::Vec3{1.0F, 2.0F, 3.0F});

            math::Vec3 color{};
            CHECK(core::ok(io::json::optionalVec3(view, "color", color)));
            CHECK(color == math::Vec3{0.25F, 0.5F, 0.75F});

            math::Vec3         invalid{};
            core::Status const status = io::json::optionalVec3(view, "bad", invalid);
            CHECK_FALSE(core::ok(status));
            if (!core::ok(status)) {
                CHECK(status.error().message.find("component.bad") != std::string::npos);
            }
        }

    } // namespace
} // namespace delta::grfx
