#pragma once

#include "Entity.hpp"
#include "SparseSet.hpp"
#include "Arena.hpp"
#include <unordered_map>
#include <typeindex>
#include <memory>
#include <vector>
#include <typeinfo>

namespace ecs {

/**
 * @brief The Registry manages entities and their components.
 * 
 * Uses a single large Arena to back all component storage pools.
 */
class Registry {
public:
    explicit Registry(size_t maxEntities = 100000) noexcept
        : m_maxEntities(maxEntities) {}

    /**
     * @brief Creates a new entity ID. Reuses IDs from the free list first.
     */
    [[nodiscard]] Entity create() {
        if (!m_freeList.empty()) {
            Entity entity = m_freeList.back();
            m_freeList.pop_back();
            return entity;
        }
        return m_nextEntity++;
    }

    /**
     * @brief Destroys an entity and removes all its components.
     */
    void destroy(Entity entity) {
        for (auto& [type, pool] : m_pools) {
            pool->remove(entity);
        }
        m_freeList.push_back(entity);
    }

    /**
     * @brief Emplaces a component on an entity.
     */
    template <typename T, typename... Args>
    T& emplace(Entity entity, Args&&... args) {
        return getPool<T>().emplace(entity, std::forward<Args>(args)...);
    }

    /**
     * @brief Removes a component from an entity.
     */
    template <typename T>
    void remove(Entity entity) {
        getPool<T>().remove(entity);
    }

    /**
     * @brief Checks if an entity has a component.
     */
    template <typename T>
    [[nodiscard]] bool has(Entity entity) const noexcept {
        auto it = m_pools.find(typeid(T));
        return it != m_pools.end() && it->second->contains(entity);
    }

    /**
     * @brief Gets a component from an entity.
     */
    template <typename T>
    [[nodiscard]] T& get(Entity entity) {
        return getPool<T>().get(entity);
    }

    /**
     * @brief Returns the pool for a specific component type.
     * Initializes it if it doesn't exist.
     */
    template <typename T>
    [[nodiscard]] Pool<T>& getPool() {
        auto it = m_pools.find(typeid(T));
        if (it == m_pools.end()) {
            // Allocate backing arrays from the Arena
            Entity* sparse = m_arena.allocate<Entity>(m_maxEntities);
            Entity* dense = m_arena.allocate<Entity>(m_maxEntities);
            T* components = m_arena.allocate<T>(m_maxEntities);

            if (!sparse || !dense || !components) {
                throw std::bad_alloc();
            }

            auto pool = std::make_unique<Pool<T>>(m_maxEntities, sparse, dense, components);
            auto ptr = pool.get();
            m_pools[typeid(T)] = std::move(pool);
            return *ptr;
        }
        return static_cast<Pool<T>&>(*it->second);
    }

    [[nodiscard]] size_t maxEntities() const noexcept { return m_maxEntities; }

private:
    size_t m_maxEntities;
    Entity m_nextEntity = 0;
    std::vector<Entity> m_freeList;
    std::unordered_map<std::type_index, std::unique_ptr<SparseSetBase>> m_pools;
    
    // 256MB Arena for component storage. Sufficient for 100k entities with many components.
    Arena<256 * 1024 * 1024> m_arena;
};

} // namespace ecs
