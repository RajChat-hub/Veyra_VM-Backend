#ifndef VEYRA_RUNTIME_RUNTIMECONTEXT_H
#define VEYRA_RUNTIME_RUNTIMECONTEXT_H

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include "veyra/Runtime/ABI.h"
#include "veyra/Runtime/Heap.h"
#include "veyra/Runtime/Value.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace veyra {
namespace runtime {

class Object;
class StringObject;
class ArrayObject;
class EnumObject;
class FunctionObject;

enum class RuntimeContextStatus : std::uint8_t {
    Ok = 0,
    InvalidArgument,
    InvalidState,
    OutOfMemory,
    AllocationFailed,
    ABIError,
    HeapError
};

struct RuntimeContextConfig {
    HeapConfig heap;
    bool auto_register_roots;
    bool auto_collect_on_allocate;
    bool strict_abi_validation;

    RuntimeContextConfig() noexcept
        : heap(),
          auto_register_roots(true),
          auto_collect_on_allocate(true),
          strict_abi_validation(true) {}
};

struct RuntimeContextStats {
    std::size_t root_count;
    std::size_t call_depth;
    std::size_t allocations;
    std::size_t collections;

    RuntimeContextStats() noexcept
        : root_count(0),
          call_depth(0),
          allocations(0),
          collections(0) {}
};

class RuntimeContext {
public:
    RuntimeContext() noexcept;
    explicit RuntimeContext(RuntimeContextConfig config) noexcept;
    ~RuntimeContext();

    RuntimeContext(const RuntimeContext&) = delete;
    RuntimeContext& operator=(const RuntimeContext&) = delete;

    RuntimeContext(RuntimeContext&&) = delete;
    RuntimeContext& operator=(RuntimeContext&&) = delete;

    const RuntimeContextConfig& getConfig() const noexcept;
    void setConfig(const RuntimeContextConfig& config) noexcept;

    const RuntimeContextStats& getStats() const noexcept;

    Heap& heap() noexcept;
    const Heap& heap() const noexcept;

    ABI& abi() noexcept;
    const ABI& abi() const noexcept;

    RuntimeContextStatus initialize() noexcept;
    void reset() noexcept;
    bool isInitialized() const noexcept;

    std::vector<Object*>& roots() noexcept;
    const std::vector<Object*>& roots() const noexcept;

    bool addRoot(Object* object) noexcept;
    bool removeRoot(Object* object) noexcept;
    void clearRoots() noexcept;
    bool isRoot(Object* object) const noexcept;

    std::size_t rootCount() const noexcept;

    void pushCallFrame() noexcept;
    bool popCallFrame() noexcept;
    std::size_t callDepth() const noexcept;

    template <typename TObject, typename... TArgs>
    TObject* allocateObject(TArgs&&... args);

    StringObject* allocateString(const std::string& value);
    StringObject* allocateString(std::string&& value);

    ArrayObject* allocateArray(std::uint32_t element_type_id, std::size_t initial_size = 0);
    EnumObject* allocateEnum(
        std::uint32_t enum_type_id,
        std::uint32_t variant_tag,
        std::size_t payload_size = 0);

    FunctionObject* allocateFunction(const std::string& name);
    FunctionObject* allocateFunction(std::string&& name);

    RuntimeContextStatus validateCallFrame(const ABICallFrame& frame) const noexcept;
    RuntimeContextStatus marshalCallFrame(
        const ABICallFrame& frame,
        std::vector<Value>& out_marshaled) const;

    std::size_t collect() noexcept;
    void clear() noexcept;

private:
    RuntimeContextConfig config_;
    RuntimeContextStats stats_;
    Heap heap_;
    ABI abi_;
    std::vector<Object*> roots_;
    bool initialized_;

private:
    RuntimeContextStatus mapABIStatus(ABIStatus status) const noexcept;
    RuntimeContextStatus mapHeapStatus(HeapStatus status) const noexcept;
};

} /* namespace runtime */
} /* namespace veyra */

// #include "veyra/Runtime/RuntimeContext.inl"

#endif /* VEYRA_RUNTIME_RUNTIMECONTEXT_H */