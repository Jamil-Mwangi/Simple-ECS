#pragma once

#include <cstddef>
#include <memory>
#include <new>

namespace ecs {

/**
 * @brief A high-performance Bump Allocator (Memory Arena).
 * 
 * Provides O(1) allocation and O(1) reset by using a pre-allocated contiguous buffer.
 */
template <size_t Size>
class Arena {
    static_assert(Size > 0, "Arena size must be greater than 0");

public:
    explicit Arena() noexcept 
        : m_buffer(std::make_unique<std::byte[]>(Size))
        , m_ptr(m_buffer.get())
        , m_space(Size) {}

    Arena(const Arena&) = delete;
    Arena& operator=(const Arena&) = delete;

    template <typename T>
    [[nodiscard]] T* allocate(size_t count = 1) noexcept {
        const size_t total_size = sizeof(T) * count;
        void* ptr = static_cast<void*>(m_ptr);
        
        if (std::align(alignof(T), total_size, ptr, m_space)) {
            T* result = static_cast<T*>(ptr);
            m_ptr = static_cast<std::byte*>(ptr) + total_size;
            m_space -= total_size;
            return result;
        }
        
        return nullptr;
    }

    void reset() noexcept {
        m_ptr = m_buffer.get();
        m_space = Size;
    }

    [[nodiscard]] size_t remaining() const noexcept {
        return m_space;
    }

private:
    std::unique_ptr<std::byte[]> m_buffer;
    std::byte* m_ptr;
    size_t m_space;
};

} // namespace ecs
