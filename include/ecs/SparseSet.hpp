#pragma once

#include "Entity.hpp"
#include <cassert>
#include <utility>
#include <new>

namespace ecs {

/**
 * @brief Non-templated base for component pools to allow polymorphic storage.
 */
class SparseSetBase {
public:
    virtual ~SparseSetBase() = default;
    virtual void remove(Entity entity) = 0;
    [[nodiscard]] virtual bool contains(Entity entity) const noexcept = 0;
    [[nodiscard]] virtual size_t size() const noexcept = 0;
    [[nodiscard]] virtual Entity entityAt(size_t index) const noexcept = 0;
};

/**
 * @brief Sparse Set implementation for component storage.
 * 
 * Provides O(1) lookup, O(1) insertion/deletion, and dense iteration.
 */
template <typename T>
class Pool : public SparseSetBase {
public:
    Pool(size_t maxEntities, Entity* sparse, Entity* dense, T* components) noexcept
        : m_capacity(maxEntities)
        , m_sparse(sparse)
        , m_dense(dense)
        , m_components(components) {
        
        for (size_t i = 0; i < m_capacity; ++i) {
            m_sparse[i] = NullEntity;
        }
    }

    template <typename... Args>
    T& emplace(Entity entity, Args&&... args) {
        assert(entity < m_capacity && "Entity ID exceeds pool capacity");
        
        if (contains(entity)) {
            m_components[m_sparse[entity]] = T{std::forward<Args>(args)...};
            return m_components[m_sparse[entity]];
        }

        const size_t index = m_size++;
        m_sparse[entity] = static_cast<Entity>(index);
        m_dense[index] = entity;
        new (&m_components[index]) T{std::forward<Args>(args)...};
        
        return m_components[index];
    }

    void remove(Entity entity) override {
        if (!contains(entity)) return;

        const Entity index = m_sparse[entity];
        const Entity lastEntity = m_dense[m_size - 1];

        // Swap with last element to maintain density
        m_dense[index] = lastEntity;
        m_components[index] = std::move(m_components[m_size - 1]);
        
        m_sparse[lastEntity] = index;
        m_sparse[entity] = NullEntity;

        --m_size;
    }

    [[nodiscard]] bool contains(Entity entity) const noexcept override {
        return entity < m_capacity && m_sparse[entity] != NullEntity;
    }

    [[nodiscard]] T& get(Entity entity) {
        assert(contains(entity));
        return m_components[m_sparse[entity]];
    }

    [[nodiscard]] const T& get(Entity entity) const {
        assert(contains(entity));
        return m_components[m_sparse[entity]];
    }

    [[nodiscard]] size_t size() const noexcept override { return m_size; }
    [[nodiscard]] Entity entityAt(size_t index) const noexcept override { return m_dense[index]; }
    [[nodiscard]] T& componentAt(size_t index) noexcept { return m_components[index]; }

private:
    Entity* m_sparse;
    Entity* m_dense;
    T* m_components;
    size_t m_capacity;
    size_t m_size = 0;
};

} // namespace ecs
