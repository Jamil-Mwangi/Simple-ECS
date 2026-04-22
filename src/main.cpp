#include "ecs/Registry.hpp"
#include "ecs/View.hpp"
#include <iostream>
#include <vector>
#include <memory>
#include <chrono>
#include <numeric>

// --- Components ---
struct Position { float x, y; };
struct Velocity { float dx, dy; };

// --- OOP Approach ---
class OOP_Entity {
public:
    virtual ~OOP_Entity() = default;
    virtual void update(float dt) = 0;
};

class PhysicsEntity : public OOP_Entity {
public:
    Position pos;
    Velocity vel;
    PhysicsEntity() : pos{0.0f, 0.0f}, vel{1.0f, 1.0f} {}
    void update(float dt) override {
        pos.x += vel.dx * dt;
        pos.y += vel.dy * dt;
    }
};

// --- Benchmark ---
int main() {
    constexpr size_t EntityCount = 100'000;
    constexpr size_t Iterations = 100;
    constexpr float dt = 0.016f;

    std::cout << "Starting Benchmark with " << EntityCount << " entities...\n";
    std::cout << "--------------------------------------------------\n";

    // --- ECS Setup ---
    ecs::Registry registry(EntityCount);
    for (size_t i = 0; i < EntityCount; ++i) {
        auto entity = registry.create();
        registry.emplace<Position>(entity, 0.0f, 0.0f);
        registry.emplace<Velocity>(entity, 1.0f, 1.0f);
    }

    // --- OOP Setup ---
    std::vector<std::unique_ptr<OOP_Entity>> oopEntities;
    oopEntities.reserve(EntityCount);
    for (size_t i = 0; i < EntityCount; ++i) {
        oopEntities.push_back(std::make_unique<PhysicsEntity>());
    }

    // --- Benchmark ECS ---
    {
        auto start = std::chrono::high_resolution_clock::now();
        
        ecs::View<Position, Velocity> view(registry);
        for (size_t i = 0; i < Iterations; ++i) {
            view.each([dt](Position& pos, Velocity& vel) {
                pos.x += vel.dx * dt;
                pos.y += vel.dy * dt;
            });
        }

        auto end = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double, std::milli> elapsed = end - start;
        std::cout << "ECS Update (View.each): " << elapsed.count() << " ms\n";
    }

    // --- Benchmark OOP ---
    {
        auto start = std::chrono::high_resolution_clock::now();
        
        for (size_t i = 0; i < Iterations; ++i) {
            for (auto& entity : oopEntities) {
                entity->update(dt);
            }
        }

        auto end = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double, std::milli> elapsed = end - start;
        std::cout << "OOP Update (Virtual Call): " << elapsed.count() << " ms\n";
    }

    std::cout << "--------------------------------------------------\n";
    std::cout << "Benchmark Complete.\n";

    return 0;
}
