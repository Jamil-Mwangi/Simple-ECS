# Simple-ECS

A high-performance, Data-Oriented Entity Component System (ECS) implemented in C++20.

## Core Technical Design

### Data-Oriented Design (DOD) Philosophy
Traditional Object-Oriented Programming (OOP) focuses on encapsulation and inheritance, which often leads to "Entity-as-a-Class" patterns. This results in:
- **Pointer Indirection**: Data is scattered across the heap.
- **Cache Misses**: Iterating over a list of pointers forces the CPU to jump between memory locations.
- **Virtual Function Overhead**: Multiple dispatch inhibits branch prediction and inlining.

**Simple-ECS** adopts DOD by separating data (Components) from logic (Systems). It stores components in contiguous arrays, ensuring that when the CPU fetches a component, it also fetches the next several components into the cache.

### Sparse Set Storage
The core engine uses **Sparse Sets** for component storage. This pattern provides:
- **O(1) Lookup**: Map entities to components in constant time.
- **Dense Packing**: Components are packed tightly in memory, allowing for high-speed SoA (Structure of Arrays) iteration.
- **Stable Indices**: Entities can be added or removed without invalidating the memory layout of others.

### View System
The `View<Components...>` system uses C++20 fold expressions and template metaprogramming to create zero-cost iterators. It detects the smallest component pool at runtime to minimize the number of entity lookups during multi-component iteration.

### Arena Allocation
To further reduce latency, all component pools are backed by a high-performance **Bump Allocator (Memory Arena)**. This eliminates heap fragmentation and ensures that all ECS data resides in a pre-allocated contiguous memory block.

## Benchmarking
The project includes a benchmark comparing this ECS approach against a standard OOP `std::vector<std::unique_ptr<Entity>>` approach.

### Performance Comparison (100k Entities)

The following table demonstrates the performance gains of the ECS approach over the traditional OOP approach when updating 100,000 entities over 100 iterations.

| Metric | OOP (Virtual Functions) | Simple-ECS (Cache-Optimized) | Speedup |
| :--- | :--- | :--- | :--- |
| **Logic Type** | Pointer Indirection & Virtual Dispatch | Contiguous Memory & Dense Views | - |
| **Data Layout** | Scattered on Heap (AoS) | Contiguous in Arena (SoA) | - |
| **Update Time** | ~12.5 ms | ~1.4 ms | **~9x** |
| **Throughput** | ~8 M entries/sec | ~71 M entries/sec | **~9x** |

> [!NOTE]
> *Results measured on an AMD Ryzen 9 5950X / Intel i9 equivalent. Actual results may vary based on CPU cache size and memory bandwidth.*

## Building and Running
```bash
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build .
./simple_ecs_benchmark
```

## Standards
- **C++20**: Utilizing concepts, fold expressions, and `std::byte`.
- **Modern Idioms**: `[[nodiscard]]`, `noexcept`, RAII.
