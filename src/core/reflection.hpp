#ifndef DELTA_GRFX_CORE_REFLECTION_HPP
#define DELTA_GRFX_CORE_REFLECTION_HPP

#include "core/type_id.hpp"
#include "core/types.hpp"

#include <array>
#include <cstddef>
#include <memory>
#include <span>
#include <string_view>
#include <type_traits>

namespace delta::grfx::core {

    using MutableFieldAddressFn = void *(*) (void *object) noexcept;
    using ConstFieldAddressFn   = void const *(*) (void const *object) noexcept;

    // FieldInfo 是字段级 schema 的最小基础，用于支撑后续编辑、查询、验证和 AI 安全策略。
    // 字段访问以 address function 为主；offset 只是标准布局字段的调试/快速路径信息。
    struct FieldInfo {
        std::string_view      name;
        TypeId                type_id;
        usize                 size              = 0;
        usize                 alignment         = 0;
        usize                 offset            = 0;
        bool                  has_stable_offset = false;
        MutableFieldAddressFn mutable_address   = nullptr;
        ConstFieldAddressFn   const_address     = nullptr;
    };

    // TypeInfo 是类型级 schema 的只读描述，不拥有对象实例或运行时 mutation 权限。
    struct TypeInfo {
        TypeId                     id;
        std::string_view           name;
        usize                      size      = 0;
        usize                      alignment = 0;
        std::span<FieldInfo const> fields;
    };

    [[nodiscard]] inline FieldInfo const *findField(TypeInfo const &type_info, std::string_view name) noexcept {
        for (FieldInfo const &field: type_info.fields) {
            if (field.name == name) {
                return &field;
            }
        }
        return nullptr;
    }

    [[nodiscard]] inline bool hasField(TypeInfo const &type_info, std::string_view name) noexcept {
        return findField(type_info, name) != nullptr;
    }

    [[nodiscard]] inline void *fieldAddress(void *object, FieldInfo const &field) noexcept {
        if (object == nullptr) {
            return nullptr;
        }
        if (field.mutable_address != nullptr) {
            return field.mutable_address(object);
        }
        if (field.has_stable_offset) {
            return static_cast<void *>(static_cast<std::byte *>(object) + field.offset);
        }
        return nullptr;
    }

    [[nodiscard]] inline void const *fieldAddress(void const *object, FieldInfo const &field) noexcept {
        if (object == nullptr) {
            return nullptr;
        }
        if (field.const_address != nullptr) {
            return field.const_address(object);
        }
        if (field.has_stable_offset) {
            return static_cast<void const *>(static_cast<std::byte const *>(object) + field.offset);
        }
        return nullptr;
    }

    namespace detail {

        inline constexpr std::array<FieldInfo, 0> kNoFields{};

        template<typename OwnerT, typename FieldT>
        [[nodiscard]] inline usize memberOffset(FieldT OwnerT::*field) noexcept {
            OwnerT      object{};
            auto const *base_address =
                reinterpret_cast<std::byte const *>(std::addressof(object));
            auto const *field_address =
                reinterpret_cast<std::byte const *>(std::addressof(object.*field));
            return static_cast<usize>(field_address - base_address);
        }

        template<auto MemberPointer>
        struct MemberPointerTraits;

        template<typename OwnerT, typename FieldT, FieldT OwnerT::*MemberPointer>
        struct MemberPointerTraits<MemberPointer> {
            using Owner = OwnerT;
            using Field = FieldT;
        };

        template<auto MemberPointer>
        [[nodiscard]] void *mutableMemberAddress(void *object) noexcept {
            using OwnerT = typename MemberPointerTraits<MemberPointer>::Owner;
            return std::addressof(static_cast<OwnerT *>(object)->*MemberPointer);
        }

        template<auto MemberPointer>
        [[nodiscard]] void const *constMemberAddress(void const *object) noexcept {
            using OwnerT = typename MemberPointerTraits<MemberPointer>::Owner;
            return std::addressof(static_cast<OwnerT const *>(object)->*MemberPointer);
        }

        template<typename T>
        concept HasReflectedFields = requires {
            TypeTraits<T>::kFields;
        };

        template<typename T>
        constexpr std::span<FieldInfo const> reflectedFields() {
            if constexpr (HasReflectedFields<T>) {
                return TypeTraits<T>::kFields;
            } else {
                return kNoFields;
            }
        }

    } // namespace detail

    template<auto MemberPointer>
    [[nodiscard]] inline FieldInfo memberField(std::string_view name) noexcept {
        using OwnerT = typename detail::MemberPointerTraits<MemberPointer>::Owner;
        using FieldT = std::remove_cv_t<typename detail::MemberPointerTraits<MemberPointer>::Field>;

        if constexpr (std::is_standard_layout_v<OwnerT> && std::is_default_constructible_v<OwnerT>) {
            return FieldInfo{
                .name              = name,
                .type_id           = typeId<FieldT>(),
                .size              = sizeof(FieldT),
                .alignment         = alignof(FieldT),
                .offset            = detail::memberOffset(MemberPointer),
                .has_stable_offset = true,
                .mutable_address   = &detail::mutableMemberAddress<MemberPointer>,
                .const_address     = &detail::constMemberAddress<MemberPointer>,
            };
        } else {
            return FieldInfo{
                .name              = name,
                .type_id           = typeId<FieldT>(),
                .size              = sizeof(FieldT),
                .alignment         = alignof(FieldT),
                .offset            = 0,
                .has_stable_offset = false,
                .mutable_address   = &detail::mutableMemberAddress<MemberPointer>,
                .const_address     = &detail::constMemberAddress<MemberPointer>,
            };
        }
    }

    template<typename... FieldInfoT>
    [[nodiscard]] constexpr auto fieldList(FieldInfoT... fields) {
        return std::array<FieldInfo, sizeof...(FieldInfoT)>{fields...};
    }

    template<typename T>
    constexpr TypeInfo typeInfo() {
        using TypeT = std::remove_cvref_t<T>;

        return TypeInfo{
            .id        = typeId<TypeT>(),
            .name      = TypeTraits<TypeT>::kName,
            .size      = static_cast<usize>(sizeof(TypeT)),
            .alignment = static_cast<usize>(alignof(TypeT)),
            .fields    = detail::reflectedFields<TypeT>(),
        };
    }

} // namespace delta::grfx::core

#endif // DELTA_GRFX_CORE_REFLECTION_HPP
