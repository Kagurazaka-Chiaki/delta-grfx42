#ifndef DELTA_GRFX_IO_JSON_HPP
#define DELTA_GRFX_IO_JSON_HPP

#include "core/result.hpp"
#include "core/types.hpp"

#include <filesystem>
#include <nlohmann/json.hpp>
#include <string>
#include <string_view>

namespace delta::grfx::io::json {

    using Value = nlohmann::json;

    class JsonObjectView {
      public:
        JsonObjectView() = default;
        JsonObjectView(Value const &value, std::string path);

        [[nodiscard]] bool             valid() const noexcept;
        [[nodiscard]] Value const     &value() const noexcept;
        [[nodiscard]] std::string_view path() const noexcept;

        [[nodiscard]] Value const                 *optionalField(std::string_view name) const;
        [[nodiscard]] core::Result<Value const *>  requiredField(std::string_view name) const;
        [[nodiscard]] core::Result<JsonObjectView> requiredObject(std::string_view name) const;

        [[nodiscard]] core::Status requiredString(std::string_view name, std::string &out) const;
        [[nodiscard]] core::Status optionalString(std::string_view name, std::string &out) const;
        [[nodiscard]] core::Status optionalPath(std::string_view name, std::filesystem::path &out) const;
        [[nodiscard]] core::Status optionalBool(std::string_view name, bool &out) const;
        [[nodiscard]] core::Status optionalFloat(std::string_view name, core::f32 &out) const;
        [[nodiscard]] core::Status requiredInt(std::string_view name, int &out) const;
        [[nodiscard]] core::Status requiredPositiveInt(std::string_view name, int &out) const;
        [[nodiscard]] core::Status requiredUnsigned(std::string_view name, core::u64 &out) const;

        [[nodiscard]] std::string fieldPath(std::string_view name) const;

      private:
        Value const *value_ = nullptr;
        std::string  path_;
    };

    class JsonReader {
      public:
        [[nodiscard]] static core::Result<JsonReader> parseObject(
            std::string_view text,
            std::string_view label
        );
        [[nodiscard]] static core::Result<JsonReader> parseObjectFile(
            std::filesystem::path const &path,
            std::string_view             label
        );

        [[nodiscard]] JsonObjectView root() const;
        [[nodiscard]] Value const   &value() const noexcept;

      private:
        Value       root_;
        std::string label_;
    };

    class JsonWriter {
      public:
        [[nodiscard]] static JsonWriter object();
        [[nodiscard]] static JsonWriter array();

        [[nodiscard]] Value       &value() noexcept;
        [[nodiscard]] Value const &value() const noexcept;

        void set(std::string_view name, Value value);
        void setString(std::string_view name, std::string_view value);
        void setInt(std::string_view name, int value);
        void setUnsigned(std::string_view name, core::u64 value);
        void setFloat(std::string_view name, core::f32 value);
        void setBool(std::string_view name, bool value);
        void setPath(std::string_view name, std::filesystem::path const &value);

        [[nodiscard]] std::string  dump(int indent = 2) const;
        [[nodiscard]] core::Status writeFile(std::filesystem::path const &path, int indent = 2) const;

      private:
        explicit JsonWriter(Value root);

        Value root_;
    };

    [[nodiscard]] core::Result<std::string> readTextFile(
        std::filesystem::path const &path,
        std::string_view             label
    );

    [[nodiscard]] core::Status requireObject(Value const &value, std::string_view path);
    [[nodiscard]] core::Status requireArray(Value const &value, std::string_view path);
    [[nodiscard]] core::Status readString(Value const &value, std::string_view path, std::string &out);
    [[nodiscard]] core::Status readBool(Value const &value, std::string_view path, bool &out);
    [[nodiscard]] core::Status readFloat(Value const &value, std::string_view path, core::f32 &out);
    [[nodiscard]] core::Status readInt(Value const &value, std::string_view path, int &out);
    [[nodiscard]] core::Status readUnsigned(Value const &value, std::string_view path, core::u64 &out);

} // namespace delta::grfx::io::json

#endif // DELTA_GRFX_IO_JSON_HPP
