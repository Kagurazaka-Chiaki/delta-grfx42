#include "io/json.hpp"

#include "core/result.hpp"

#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>

namespace delta::grfx::io::json {
    namespace {

        [[nodiscard]] std::string typeMessage(std::string_view path, std::string_view type_name) {
            std::string result{path};
            result += " must be ";
            result += type_name;
            result += ".";
            return result;
        }

        [[nodiscard]] core::Status ensureParentDirectory(
            std::filesystem::path const &path,
            std::string_view             label
        ) {
            std::filesystem::path const parent = path.parent_path();
            if (parent.empty()) {
                return {};
            }

            std::error_code error_code;
            std::filesystem::create_directories(parent, error_code);
            if (error_code) {
                return core::fail(
                    core::ErrorCode::IoError,
                    "Failed to create " + std::string{label} + " directory: " + error_code.message()
                );
            }
            return {};
        }

    } // namespace

    JsonObjectView::JsonObjectView(Value const &value, std::string path)
        : value_(&value)
        , path_(std::move(path)) {
    }

    bool JsonObjectView::valid() const noexcept {
        return value_ != nullptr;
    }

    Value const &JsonObjectView::value() const noexcept {
        return *value_;
    }

    std::string_view JsonObjectView::path() const noexcept {
        return path_;
    }

    Value const *JsonObjectView::optionalField(std::string_view name) const {
        if (value_ == nullptr || !value_->is_object()) {
            return nullptr;
        }
        auto const found = value_->find(std::string{name});
        if (found == value_->end() || found->is_null()) {
            return nullptr;
        }
        return &*found;
    }

    core::Result<Value const *> JsonObjectView::requiredField(std::string_view name) const {
        if (value_ == nullptr || !value_->is_object()) {
            return core::fail(core::ErrorCode::ParseError, typeMessage(path_, "an object"));
        }

        auto const found = value_->find(std::string{name});
        if (found == value_->end() || found->is_null()) {
            return core::fail(core::ErrorCode::ParseError, fieldPath(name) + " is required.");
        }
        return &*found;
    }

    core::Result<JsonObjectView> JsonObjectView::requiredObject(std::string_view name) const {
        core::Result<Value const *> const field = requiredField(name);
        if (!core::ok(field)) {
            return core::fail(field.error());
        }
        if (!(*field)->is_object()) {
            return core::fail(core::ErrorCode::ParseError, typeMessage(fieldPath(name), "an object"));
        }
        return JsonObjectView{**field, fieldPath(name)};
    }

    core::Status JsonObjectView::requiredString(std::string_view name, std::string &out) const {
        core::Result<Value const *> const field = requiredField(name);
        if (!core::ok(field)) {
            return core::fail(field.error());
        }
        return readString(**field, fieldPath(name), out);
    }

    core::Status JsonObjectView::optionalString(std::string_view name, std::string &out) const {
        Value const *field = optionalField(name);
        if (field == nullptr) {
            return {};
        }
        return readString(*field, fieldPath(name), out);
    }

    core::Status JsonObjectView::optionalPath(std::string_view name, std::filesystem::path &out) const {
        std::string        value;
        core::Status const status = optionalString(name, value);
        if (!core::ok(status)) {
            return status;
        }
        if (!value.empty()) {
            out = value;
        }
        return {};
    }

    core::Status JsonObjectView::optionalBool(std::string_view name, bool &out) const {
        Value const *field = optionalField(name);
        if (field == nullptr) {
            return {};
        }
        return readBool(*field, fieldPath(name), out);
    }

    core::Status JsonObjectView::optionalFloat(std::string_view name, core::f32 &out) const {
        Value const *field = optionalField(name);
        if (field == nullptr) {
            return {};
        }
        return readFloat(*field, fieldPath(name), out);
    }

    core::Status JsonObjectView::requiredInt(std::string_view name, int &out) const {
        core::Result<Value const *> const field = requiredField(name);
        if (!core::ok(field)) {
            return core::fail(field.error());
        }
        return readInt(**field, fieldPath(name), out);
    }

    core::Status JsonObjectView::requiredPositiveInt(std::string_view name, int &out) const {
        core::Status const status = requiredInt(name, out);
        if (!core::ok(status)) {
            return status;
        }
        if (out <= 0) {
            return core::fail(core::ErrorCode::InvalidArgument, fieldPath(name) + " must be positive.");
        }
        return {};
    }

    core::Status JsonObjectView::requiredUnsigned(std::string_view name, core::u64 &out) const {
        core::Result<Value const *> const field = requiredField(name);
        if (!core::ok(field)) {
            return core::fail(field.error());
        }
        return readUnsigned(**field, fieldPath(name), out);
    }

    std::string JsonObjectView::fieldPath(std::string_view name) const {
        std::string result{path_};
        result.push_back('.');
        result.append(name);
        return result;
    }

    core::Result<JsonReader> JsonReader::parseObject(std::string_view text, std::string_view label) {
        Value root = Value::parse(text, nullptr, false);
        if (root.is_discarded()) {
            return core::fail(core::ErrorCode::ParseError, "Failed to parse " + std::string{label} + " JSON.");
        }
        if (!root.is_object()) {
            return core::fail(core::ErrorCode::ParseError, std::string{label} + " JSON root must be an object.");
        }

        JsonReader reader;
        reader.root_  = std::move(root);
        reader.label_ = std::string{label};
        return reader;
    }

    core::Result<JsonReader> JsonReader::parseObjectFile(
        std::filesystem::path const &path,
        std::string_view             label
    ) {
        core::Result<std::string> const text = readTextFile(path, label);
        if (!core::ok(text)) {
            return core::fail(text.error());
        }
        core::Result<JsonReader> reader = parseObject(*text, label);
        if (!core::ok(reader)) {
            return core::fail(reader.error().code, reader.error().message + ": " + path.string());
        }
        return reader;
    }

    JsonObjectView JsonReader::root() const {
        return JsonObjectView{root_, label_};
    }

    Value const &JsonReader::value() const noexcept {
        return root_;
    }

    JsonWriter JsonWriter::object() {
        return JsonWriter{Value::object()};
    }

    JsonWriter JsonWriter::array() {
        return JsonWriter{Value::array()};
    }

    Value &JsonWriter::value() noexcept {
        return root_;
    }

    Value const &JsonWriter::value() const noexcept {
        return root_;
    }

    void JsonWriter::set(std::string_view name, Value value) {
        root_[std::string{name}] = std::move(value);
    }

    void JsonWriter::setString(std::string_view name, std::string_view value) {
        set(name, std::string{value});
    }

    void JsonWriter::setInt(std::string_view name, int value) {
        set(name, value);
    }

    void JsonWriter::setUnsigned(std::string_view name, core::u64 value) {
        set(name, value);
    }

    void JsonWriter::setFloat(std::string_view name, core::f32 value) {
        set(name, value);
    }

    void JsonWriter::setBool(std::string_view name, bool value) {
        set(name, value);
    }

    void JsonWriter::setPath(std::string_view name, std::filesystem::path const &value) {
        set(name, value.generic_string());
    }

    std::string JsonWriter::dump(int indent) const {
        return root_.dump(indent);
    }

    core::Status JsonWriter::writeFile(std::filesystem::path const &path, int indent) const {
        core::Status const directory_status = ensureParentDirectory(path, "JSON");
        if (!core::ok(directory_status)) {
            return directory_status;
        }

        std::ofstream file(path, std::ios::out | std::ios::binary);
        if (!file.is_open()) {
            return core::fail(core::ErrorCode::IoError, "Failed to open JSON file: " + path.string());
        }
        file << dump(indent) << '\n';
        if (!file) {
            return core::fail(core::ErrorCode::IoError, "Failed to write JSON file: " + path.string());
        }
        return {};
    }

    JsonWriter::JsonWriter(Value root)
        : root_(std::move(root)) {
    }

    core::Result<std::string> readTextFile(std::filesystem::path const &path, std::string_view label) {
        std::error_code error_code;
        if (!std::filesystem::exists(path, error_code)) {
            if (error_code) {
                return core::fail(core::ErrorCode::IoError, "Failed to inspect " + std::string{label} + " file: " + error_code.message());
            }
            return core::fail(core::ErrorCode::FileNotFound, std::string{label} + " file does not exist: " + path.string());
        }
        if (std::filesystem::is_directory(path, error_code)) {
            return core::fail(core::ErrorCode::InvalidArgument, std::string{label} + " path is a directory: " + path.string());
        }
        if (error_code) {
            return core::fail(core::ErrorCode::IoError, "Failed to inspect " + std::string{label} + " file: " + error_code.message());
        }

        std::ifstream file(path, std::ios::binary);
        if (!file.is_open()) {
            return core::fail(core::ErrorCode::IoError, "Failed to open " + std::string{label} + " file: " + path.string());
        }

        std::ostringstream stream;
        stream << file.rdbuf();
        if (!file.good() && !file.eof()) {
            return core::fail(core::ErrorCode::IoError, "Failed to read " + std::string{label} + " file: " + path.string());
        }
        return stream.str();
    }

    core::Status requireObject(Value const &value, std::string_view path) {
        if (!value.is_object()) {
            return core::fail(core::ErrorCode::ParseError, typeMessage(path, "an object"));
        }
        return {};
    }

    core::Status requireArray(Value const &value, std::string_view path) {
        if (!value.is_array()) {
            return core::fail(core::ErrorCode::ParseError, typeMessage(path, "an array"));
        }
        return {};
    }

    core::Status readString(Value const &value, std::string_view path, std::string &out) {
        if (!value.is_string()) {
            return core::fail(core::ErrorCode::ParseError, typeMessage(path, "a string"));
        }
        out = value.get<std::string>();
        return {};
    }

    core::Status readBool(Value const &value, std::string_view path, bool &out) {
        if (!value.is_boolean()) {
            return core::fail(core::ErrorCode::ParseError, typeMessage(path, "a boolean"));
        }
        out = value.get<bool>();
        return {};
    }

    core::Status readFloat(Value const &value, std::string_view path, core::f32 &out) {
        if (!value.is_number()) {
            return core::fail(core::ErrorCode::ParseError, typeMessage(path, "a number"));
        }
        out = value.get<core::f32>();
        return {};
    }

    core::Status readInt(Value const &value, std::string_view path, int &out) {
        if (!value.is_number_integer()) {
            return core::fail(core::ErrorCode::ParseError, typeMessage(path, "an integer"));
        }
        out = value.get<int>();
        return {};
    }

    core::Status readUnsigned(Value const &value, std::string_view path, core::u64 &out) {
        if (!value.is_number_unsigned()) {
            return core::fail(core::ErrorCode::ParseError, typeMessage(path, "an unsigned integer"));
        }
        out = value.get<core::u64>();
        return {};
    }

} // namespace delta::grfx::io::json
