#ifndef DELTA_GRFX_SCENE_COMPONENT_STORAGE_HPP
#define DELTA_GRFX_SCENE_COMPONENT_STORAGE_HPP

#include <cassert>
#include <cstddef>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

namespace delta::grfx::scene {

    // WorldComponentStorage 是 World 内部的泛型 component 列存储。
    // 它只按 C++ 类型保存普通 scene component，不表达 schema、editor、render 或 command 语义。
    class WorldComponentStorage {
      public:
        void clear() noexcept {
            columns_.clear();
            entity_count_ = 0;
        }

        void resizeEntities(std::size_t entity_count) {
            entity_count_ = entity_count;
            for (auto &column: columns_) {
                column.storage->resize(entity_count_);
            }
        }

        void clearEntity(std::size_t entity_index) noexcept {
            if (entity_index >= entity_count_) {
                return;
            }

            for (auto &column: columns_) {
                column.storage->clearEntity(entity_index);
            }
        }

        template<typename ComponentT>
        [[nodiscard]] bool has(std::size_t entity_index) const noexcept {
            ComponentColumn<ComponentT> const *column = findColumn<ComponentT>();
            return column != nullptr && entity_index < entity_count_ && column->components[entity_index].has_value();
        }

        template<typename ComponentT>
        [[nodiscard]] ComponentT const &get(std::size_t entity_index) const noexcept {
            ComponentColumn<ComponentT> const *column = findColumn<ComponentT>();
            assert(column != nullptr);
            assert(entity_index < entity_count_);
            assert(column->components[entity_index].has_value());
            return *column->components[entity_index];
        }

        template<typename ComponentT>
        void set(std::size_t entity_index, ComponentT component) {
            assert(entity_index < entity_count_);
            ComponentColumn<ComponentT> &column = ensureColumn<ComponentT>();
            column.components[entity_index]     = std::move(component);
        }

        template<typename ComponentT>
        bool remove(std::size_t entity_index) noexcept {
            ComponentColumn<ComponentT> *column = findColumn<ComponentT>();
            if (column == nullptr || entity_index >= entity_count_ || !column->components[entity_index].has_value()) {
                return false;
            }

            column->components[entity_index].reset();
            return true;
        }

      private:
        struct ComponentColumnBase {
            virtual ~ComponentColumnBase()                              = default;
            virtual void resize(std::size_t entity_count)               = 0;
            virtual void clearEntity(std::size_t entity_index) noexcept = 0;
        };

        template<typename ComponentT>
        struct ComponentColumn final : ComponentColumnBase {
            std::vector<std::optional<ComponentT>> components;

            explicit ComponentColumn(std::size_t entity_count)
                : components(entity_count) {
            }

            void resize(std::size_t entity_count) override {
                components.resize(entity_count);
            }

            void clearEntity(std::size_t entity_index) noexcept override {
                if (entity_index < components.size()) {
                    components[entity_index].reset();
                }
            }
        };

        struct ColumnEntry {
            void const                          *key = nullptr;
            std::unique_ptr<ComponentColumnBase> storage;
        };

        template<typename ComponentT>
        [[nodiscard]] static void const *componentKey() noexcept {
            static char key;
            return &key;
        }

        template<typename ComponentT>
        [[nodiscard]] ComponentColumn<ComponentT> *findColumn() noexcept {
            void const *key = componentKey<ComponentT>();
            for (ColumnEntry &entry: columns_) {
                if (entry.key == key) {
                    return static_cast<ComponentColumn<ComponentT> *>(entry.storage.get());
                }
            }
            return nullptr;
        }

        template<typename ComponentT>
        [[nodiscard]] ComponentColumn<ComponentT> const *findColumn() const noexcept {
            void const *key = componentKey<ComponentT>();
            for (ColumnEntry const &entry: columns_) {
                if (entry.key == key) {
                    return static_cast<ComponentColumn<ComponentT> const *>(entry.storage.get());
                }
            }
            return nullptr;
        }

        template<typename ComponentT>
        [[nodiscard]] ComponentColumn<ComponentT> &ensureColumn() {
            if (ComponentColumn<ComponentT> *column = findColumn<ComponentT>(); column != nullptr) {
                return *column;
            }

            auto  column = std::make_unique<ComponentColumn<ComponentT>>(entity_count_);
            auto *raw    = column.get();
            columns_.push_back(ColumnEntry{
                .key     = componentKey<ComponentT>(),
                .storage = std::move(column),
            });
            return *raw;
        }

        std::vector<ColumnEntry> columns_;
        std::size_t              entity_count_ = 0;
    };

} // namespace delta::grfx::scene

#endif // DELTA_GRFX_SCENE_COMPONENT_STORAGE_HPP
