#include "asset/gltf/gltf_accessor_reader.hpp"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <limits>

#define TINYGLTF_NOEXCEPTION
#define TINYGLTF_NO_STB_IMAGE
#define TINYGLTF_NO_STB_IMAGE_WRITE
#include <tiny_gltf.h>

namespace delta::grfx::asset::gltf {
    namespace {

        [[nodiscard]] core::usize componentSize(int component_type) noexcept {
            switch (component_type) {
                case TINYGLTF_COMPONENT_TYPE_BYTE:
                case TINYGLTF_COMPONENT_TYPE_UNSIGNED_BYTE:
                    return 1U;
                case TINYGLTF_COMPONENT_TYPE_SHORT:
                case TINYGLTF_COMPONENT_TYPE_UNSIGNED_SHORT:
                    return 2U;
                case TINYGLTF_COMPONENT_TYPE_INT:
                case TINYGLTF_COMPONENT_TYPE_UNSIGNED_INT:
                case TINYGLTF_COMPONENT_TYPE_FLOAT:
                    return 4U;
                case TINYGLTF_COMPONENT_TYPE_DOUBLE:
                    return 8U;
                default:
                    return 0U;
            }
        }

        [[nodiscard]] core::usize componentCount(int type) noexcept {
            switch (type) {
                case TINYGLTF_TYPE_SCALAR:
                    return 1U;
                case TINYGLTF_TYPE_VEC2:
                    return 2U;
                case TINYGLTF_TYPE_VEC3:
                    return 3U;
                case TINYGLTF_TYPE_VEC4:
                    return 4U;
                case TINYGLTF_TYPE_MAT2:
                    return 4U;
                case TINYGLTF_TYPE_MAT3:
                    return 9U;
                case TINYGLTF_TYPE_MAT4:
                    return 16U;
                default:
                    return 0U;
            }
        }

        template<typename T>
        [[nodiscard]] T readPod(unsigned char const *data) noexcept {
            T value{};
            std::memcpy(&value, data, sizeof(T));
            return value;
        }

        [[nodiscard]] core::Result<float> readComponentAsFloat(
            unsigned char const *data,
            int                  component_type,
            bool                 normalized
        ) {
            switch (component_type) {
                case TINYGLTF_COMPONENT_TYPE_FLOAT:
                    return readPod<float>(data);
                case TINYGLTF_COMPONENT_TYPE_UNSIGNED_BYTE: {
                    core::u8 const value = readPod<core::u8>(data);
                    return normalized ? static_cast<float>(value) / 255.0F : static_cast<float>(value);
                }
                case TINYGLTF_COMPONENT_TYPE_UNSIGNED_SHORT: {
                    core::u16 const value = readPod<core::u16>(data);
                    return normalized ? static_cast<float>(value) / 65535.0F : static_cast<float>(value);
                }
                case TINYGLTF_COMPONENT_TYPE_BYTE: {
                    std::int8_t const value = readPod<std::int8_t>(data);
                    return normalized ? std::max(-1.0F, static_cast<float>(value) / 127.0F) : static_cast<float>(value);
                }
                case TINYGLTF_COMPONENT_TYPE_SHORT: {
                    std::int16_t const value = readPod<std::int16_t>(data);
                    return normalized ? std::max(-1.0F, static_cast<float>(value) / 32767.0F) : static_cast<float>(value);
                }
                default:
                    return core::fail(core::ErrorCode::UnsupportedFormat, "Accessor component cannot be decoded as float.");
            }
        }

    } // namespace

    core::Result<GltfAccessorView> makeAccessorView(tinygltf::Model const &model, int accessor_index) {
        if (accessor_index < 0 || static_cast<core::usize>(accessor_index) >= model.accessors.size()) {
            return core::fail(core::ErrorCode::InvalidArgument, "GLB accessor index is out of range.");
        }

        tinygltf::Accessor const &accessor = model.accessors[static_cast<core::usize>(accessor_index)];
        if (accessor.bufferView < 0 || static_cast<core::usize>(accessor.bufferView) >= model.bufferViews.size()) {
            return core::fail(core::ErrorCode::InvalidArgument, "GLB accessor bufferView is out of range.");
        }

        tinygltf::BufferView const &buffer_view = model.bufferViews[static_cast<core::usize>(accessor.bufferView)];
        if (buffer_view.buffer < 0 || static_cast<core::usize>(buffer_view.buffer) >= model.buffers.size()) {
            return core::fail(core::ErrorCode::InvalidArgument, "GLB bufferView buffer is out of range.");
        }

        tinygltf::Buffer const &buffer = model.buffers[static_cast<core::usize>(buffer_view.buffer)];

        core::usize const component_size  = componentSize(accessor.componentType);
        core::usize const component_count = componentCount(accessor.type);
        if (component_size == 0U || component_count == 0U) {
            return core::fail(core::ErrorCode::UnsupportedFormat, "GLB accessor component type or value type is unsupported.");
        }

        core::usize const element_size = component_size * component_count;
        core::usize const byte_stride  = accessor.ByteStride(buffer_view) > 0
                                           ? static_cast<core::usize>(accessor.ByteStride(buffer_view))
                                           : element_size;
        core::usize const byte_offset  = static_cast<core::usize>(buffer_view.byteOffset + accessor.byteOffset);
        core::usize const byte_count   = accessor.count == 0 ? 0U : (static_cast<core::usize>(accessor.count - 1U) * byte_stride + element_size);
        if (byte_offset > buffer.data.size() || byte_count > buffer.data.size() - byte_offset) {
            return core::fail(core::ErrorCode::ParseError, "GLB accessor range exceeds backing buffer.");
        }

        return GltfAccessorView{
            .data            = buffer.data.data() + byte_offset,
            .count           = static_cast<core::usize>(accessor.count),
            .byte_stride     = byte_stride,
            .component_size  = component_size,
            .component_count = component_count,
            .component_type  = accessor.componentType,
            .type            = accessor.type,
            .normalized      = accessor.normalized,
        };
    }

    core::Result<core::u32> readAccessorIndex(GltfAccessorView const &view, core::usize element) {
        if (element >= view.count || view.component_count != 1U) {
            return core::fail(core::ErrorCode::InvalidArgument, "GLB index accessor element is out of range.");
        }

        unsigned char const *data = view.data + element * view.byte_stride;
        switch (view.component_type) {
            case TINYGLTF_COMPONENT_TYPE_UNSIGNED_BYTE:
                return static_cast<core::u32>(readPod<core::u8>(data));
            case TINYGLTF_COMPONENT_TYPE_UNSIGNED_SHORT:
                return static_cast<core::u32>(readPod<core::u16>(data));
            case TINYGLTF_COMPONENT_TYPE_UNSIGNED_INT:
                return readPod<core::u32>(data);
            default:
                return core::fail(core::ErrorCode::UnsupportedFormat, "GLB index accessor component type is unsupported.");
        }
    }

    core::Result<float> readAccessorScalar(GltfAccessorView const &view, core::usize element) {
        if (element >= view.count || view.component_count < 1U) {
            return core::fail(core::ErrorCode::InvalidArgument, "GLB scalar accessor element is out of range.");
        }
        return readComponentAsFloat(view.data + element * view.byte_stride, view.component_type, view.normalized);
    }

    core::Result<math::Vec2> readAccessorVec2(GltfAccessorView const &view, core::usize element) {
        if (element >= view.count || view.component_count < 2U) {
            return core::fail(core::ErrorCode::InvalidArgument, "GLB vec2 accessor element is out of range.");
        }
        unsigned char const *base = view.data + element * view.byte_stride;
        core::Result<float>  x    = readComponentAsFloat(base, view.component_type, view.normalized);
        core::Result<float>  y    = readComponentAsFloat(base + view.component_size, view.component_type, view.normalized);
        if (!core::ok(x)) {
            return core::fail(x.error());
        }
        if (!core::ok(y)) {
            return core::fail(y.error());
        }
        return math::Vec2{*x, *y};
    }

    core::Result<math::Vec3> readAccessorVec3(GltfAccessorView const &view, core::usize element) {
        if (element >= view.count || view.component_count < 3U) {
            return core::fail(core::ErrorCode::InvalidArgument, "GLB vec3 accessor element is out of range.");
        }
        unsigned char const *base = view.data + element * view.byte_stride;
        core::Result<float>  x    = readComponentAsFloat(base, view.component_type, view.normalized);
        core::Result<float>  y    = readComponentAsFloat(base + view.component_size, view.component_type, view.normalized);
        core::Result<float>  z    = readComponentAsFloat(base + 2U * view.component_size, view.component_type, view.normalized);
        if (!core::ok(x)) {
            return core::fail(x.error());
        }
        if (!core::ok(y)) {
            return core::fail(y.error());
        }
        if (!core::ok(z)) {
            return core::fail(z.error());
        }
        return math::Vec3{*x, *y, *z};
    }

    core::Result<math::Vec4> readAccessorVec4(GltfAccessorView const &view, core::usize element) {
        if (element >= view.count || view.component_count < 4U) {
            return core::fail(core::ErrorCode::InvalidArgument, "GLB vec4 accessor element is out of range.");
        }
        unsigned char const *base = view.data + element * view.byte_stride;
        core::Result<float>  x    = readComponentAsFloat(base, view.component_type, view.normalized);
        core::Result<float>  y    = readComponentAsFloat(base + view.component_size, view.component_type, view.normalized);
        core::Result<float>  z    = readComponentAsFloat(base + 2U * view.component_size, view.component_type, view.normalized);
        core::Result<float>  w    = readComponentAsFloat(base + 3U * view.component_size, view.component_type, view.normalized);
        if (!core::ok(x)) {
            return core::fail(x.error());
        }
        if (!core::ok(y)) {
            return core::fail(y.error());
        }
        if (!core::ok(z)) {
            return core::fail(z.error());
        }
        if (!core::ok(w)) {
            return core::fail(w.error());
        }
        return math::Vec4{*x, *y, *z, *w};
    }

} // namespace delta::grfx::asset::gltf
