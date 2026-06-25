#ifndef VEYRA_RUNTIME_HEAP_H
#define VEYRA_RUNTIME_HEAP_H

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include "veyra/Runtime/Object.h"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace veyra {
namespace runtime {

class RuntimeContext;

enum class HeapStatus : std::uint8_t {
    Ok = 0,
    InvalidArgument,
    OutOfMemory,
    InvalidState
};

struct HeapStats {
    std::size_t object_count;
    std::size_t bytes_allocated;
    std::size_t bytes_peak;
    std::size_t collections;
    std::size_t reclaimed_objects;
    std::size_t reclaimed_bytes;

    HeapStats() noexcept
        : object_count(0),
          bytes_allocated(0),
          bytes_peak(0),
          collections(0),
          reclaimed_objects(0),
          reclaimed_bytes(0) {}
};

struct HeapConfig {
    std::size_t initial_threshold_bytes;
    std::size_t growth_factor_percent;
    bool auto_collect;
    bool zero_initialize;

    HeapConfig() noexcept
        : initial_threshold_bytes(1024 * 1024),
          growth_factor_percent(200),
          auto_collect(true),
          zero_initialize(false) {}
};

class Heap {
public:
    Heap() noexcept;
    explicit Heap(HeapConfig config) noexcept;
    ~Heap();

    Heap(const Heap&) = delete;
    Heap& operator=(const Heap&) = delete;

    Heap(Heap&&) = delete;
    Heap& operator=(Heap&&) = delete;

    const HeapConfig& getConfig() const noexcept;
    void setConfig(const HeapConfig& config) noexcept;

    const HeapStats& getStats() const noexcept;

    void setOwnerContext(RuntimeContext* context) noexcept;
    RuntimeContext* getOwnerContext() const noexcept;

    template <typename TObject, typename... TArgs>
    TObject* allocate(TArgs&&... args);

    HeapStatus registerObject(Object* object) noexcept;
    bool destroyObject(Object* object) noexcept;

    void mark(Object* object) noexcept;
    void markAll(const std::vector<Object*>& roots) noexcept;

    std::size_t collect() noexcept;
    void clear() noexcept;

    bool shouldCollect() const noexcept;
    bool isManaged(Object* object) const noexcept;

    Object* head() const noexcept;
    std::size_t thresholdBytes() const noexcept;

private:
    HeapConfig config_;
    HeapStats stats_;
    RuntimeContext* owner_context_;
    Object* head_;
    std::size_t threshold_bytes_;

private:
    std::size_t computeNextThreshold() const noexcept;
    void unlinkAndDeleteUnmarked() noexcept;
    static std::size_t safeObjectSize(const Object* object) noexcept;
};

} /* namespace runtime */
} /* namespace veyra */

// #include "veyra/Runtime/Heap.inl"

#endif /* VEYRA_RUNTIME_HEAP_H */