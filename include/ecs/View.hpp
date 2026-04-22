#pragma once

#include "Registry.hpp"
#include <iterator>
#include <type_traits>

namespace ecs {

/**
 * @brief A View allows iterating over entities that possess a specific set of components.
 * 
 * It optimizes iteration by picking the smallest component pool and uses fold expressions 
 * for membership checks.
 */
template <typename... Cs>
class View {
public:
    explicit View(Registry& registry) : m_registry(registry) {
        m_iteratorPool = findSmallestPool();
    }

    struct Iterator {
        using iterator_category = std::forward_iterator_tag;
        using value_type = Entity;
        using difference_type = std::ptrdiff_t;
        using pointer = Entity*;
        using reference = Entity&;

        Iterator(Registry& reg, SparseSetBase* pool, size_t index)
            : m_registry(reg), m_pool(pool), m_index(index) {
            moveToNextValid();
        }

        [[nodiscard]] Entity operator*() const noexcept { 
            return m_pool->entityAt(m_index); 
        }

        Iterator& operator++() {
            ++m_index;
            moveToNextValid();
            return *this;
        }

        [[nodiscard]] bool operator==(const Iterator& other) const noexcept { 
            return m_index == other.m_index; 
        }

        [[nodiscard]] bool operator!=(const Iterator& other) const noexcept { 
            return !(*this == other); 
        }

    private:
        void moveToNextValid() {
            while (m_index < m_pool->size()) {
                Entity entity = m_pool->entityAt(m_index);
                // Fold expression to check if entity has all required components
                if ((m_registry.template has<Cs>(entity) && ...)) {
                    break;
                }
                ++m_index;
            }
        }

        Registry& m_registry;
        SparseSetBase* m_pool;
        size_t m_index;
    };

    [[nodiscard]] Iterator begin() { return Iterator(m_registry, m_iteratorPool, 0); }
    [[nodiscard]] Iterator end() { return Iterator(m_registry, m_iteratorPool, m_iteratorPool->size()); }

    /**
     * @brief Executes a function for each entity in the view.
     * Supports lambdas taking (Entity, Cs&...) or just (Cs&...).
     */
    template <typename Func>
    void each(Func&& func) {
        for (auto entity : *this) {
            if constexpr (std::is_invocable_v<Func, Entity, Cs&...>) {
                func(entity, m_registry.template get<Cs>(entity)...);
            } else {
                func(m_registry.template get<Cs>(entity)...);
            }
        }
    }

private:
    [[nodiscard]] SparseSetBase* findSmallestPool() {
        SparseSetBase* smallest = nullptr;
        
        auto check = [&](auto* pool) {
            if (!smallest || pool->size() < smallest->size()) {
                smallest = pool;
            }
        };

        // Fold expression to find the smallest pool among components
        (check(&m_registry.template getPool<Cs>()), ...);
        return smallest;
    }

    Registry& m_registry;
    SparseSetBase* m_iteratorPool;
};

} // namespace ecs
