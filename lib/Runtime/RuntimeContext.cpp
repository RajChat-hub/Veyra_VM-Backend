#include "veyra/Runtime/RuntimeContext.h"

#include "veyra/Runtime/Object.h"
#include "veyra/Runtime/StringObject.h"
#include "veyra/Runtime/ArrayObject.h"
#include "veyra/Runtime/EnumObject.h"
#include "veyra/Runtime/FunctionObject.h"

#include <algorithm>

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

namespace veyra {
namespace runtime {

/* ========================================================================= */
/* Constructors / Destructor                                                 */
/* ========================================================================= */

RuntimeContext::RuntimeContext() noexcept
    : RuntimeContext(RuntimeContextConfig()) {}

RuntimeContext::RuntimeContext(RuntimeContextConfig config) noexcept
    : config_(config),
      stats_(),
      heap_(config.heap),
      abi_(),
      roots_(),
      initialized_(false) {
    heap_.setOwnerContext(this);
}

RuntimeContext::~RuntimeContext() {
    clear();
}

/* ========================================================================= */
/* Config / Stats                                                            */
/* ========================================================================= */

const RuntimeContextConfig& RuntimeContext::getConfig() const noexcept {
    return config_;
}

void RuntimeContext::setConfig(const RuntimeContextConfig& config) noexcept {
    config_ = config_;
}

const RuntimeContextStats& RuntimeContext::getStats() const noexcept {
    return stats_;
}

/* ========================================================================= */
/* Components                                                                */
/* ========================================================================= */

Heap& RuntimeContext::heap() noexcept {
    return heap_;
}

const Heap& RuntimeContext::heap() const noexcept {
    return heap_;
}

ABI& RuntimeContext::abi() noexcept {
    return abi_;
}

const ABI& RuntimeContext::abi() const noexcept {
    return abi_;
}

/* ========================================================================= */
/* Lifecycle                                                                 */
/* ========================================================================= */

RuntimeContextStatus RuntimeContext::initialize() noexcept {
    if (initialized_) {
        return RuntimeContextStatus::InvalidState;
    }

    heap_.setConfig(config_.heap);
    heap_.setOwnerContext(this);

    initialized_ = true;
    return RuntimeContextStatus::Ok;
}

void RuntimeContext::reset() noexcept {
    clear();
    stats_ = RuntimeContextStats{};
    initialized_ = false;
}

bool RuntimeContext::isInitialized() const noexcept {
    return initialized_;
}

/* ========================================================================= */
/* Roots                                                                     */
/* ========================================================================= */

std::vector<Object*>& RuntimeContext::roots() noexcept {
    return roots_;
}

const std::vector<Object*>& RuntimeContext::roots() const noexcept {
    return roots_;
}

bool RuntimeContext::addRoot(Object* object) noexcept {
    if (!object) return false;

    if (!isRoot(object)) {
        roots_.push_back(object);
        stats_.root_count = roots_.size();
    }
    return true;
}

bool RuntimeContext::removeRoot(Object* object) noexcept {
    auto it = std::find(roots_.begin(), roots_.end(), object);
    if (it == roots_.end()) return false;

    roots_.erase(it);
    stats_.root_count = roots_.size();
    return true;
}

void RuntimeContext::clearRoots() noexcept {
    roots_.clear();
    stats_.root_count = 0;
}

bool RuntimeContext::isRoot(Object* object) const noexcept {
    return std::find(roots_.begin(), roots_.end(), object) != roots_.end();
}

std::size_t RuntimeContext::rootCount() const noexcept {
    return roots_.size();
}

/* ========================================================================= */
/* Call Frames                                                               */
/* ========================================================================= */

void RuntimeContext::pushCallFrame() noexcept {
    stats_.call_depth++;
}

bool RuntimeContext::popCallFrame() noexcept {
    if (stats_.call_depth == 0) return false;
    stats_.call_depth--;
    return true;
}

std::size_t RuntimeContext::callDepth() const noexcept {
    return stats_.call_depth;
}

/* ========================================================================= */
/* Allocation                                                                */
/* ========================================================================= */

template <typename TObject, typename... TArgs>
TObject* RuntimeContext::allocateObject(TArgs&&... args) {
    TObject* obj = heap_.allocate<TObject>(std::forward<TArgs>(args)...);
    if (!obj) return nullptr;

    stats_.allocations++;

    if (config_.auto_register_roots) {
        addRoot(obj);
    }

    return obj;
}

StringObject* RuntimeContext::allocateString(const std::string& value) {
    return allocateObject<StringObject>(value);
}

StringObject* RuntimeContext::allocateString(std::string&& value) {
    return allocateObject<StringObject>(std::move(value));
}

ArrayObject* RuntimeContext::allocateArray(
    std::uint32_t element_type_id,
    std::size_t initial_size) {
    return allocateObject<ArrayObject>(element_type_id, initial_size);
}

EnumObject* RuntimeContext::allocateEnum(
    std::uint32_t enum_type_id,
    std::uint32_t variant_tag,
    std::size_t payload_size) {
    return allocateObject<EnumObject>(enum_type_id, variant_tag, payload_size);
}

FunctionObject* RuntimeContext::allocateFunction(const std::string& name) {
    return allocateObject<FunctionObject>(name);
}

FunctionObject* RuntimeContext::allocateFunction(std::string&& name) {
    return allocateObject<FunctionObject>(std::move(name));
}

/* ========================================================================= */
/* ABI Integration                                                           */
/* ========================================================================= */

RuntimeContextStatus RuntimeContext::validateCallFrame(
    const ABICallFrame& frame) const noexcept {
    ABIResult result = abi_.validateCallFrame(frame);
    return mapABIStatus(result.status);
}

RuntimeContextStatus RuntimeContext::marshalCallFrame(
    const ABICallFrame& frame,
    std::vector<Value>& out_marshaled) const {
    ABIResult result = abi_.marshalArguments(frame, out_marshaled);
    return mapABIStatus(result.status);
}

/* ========================================================================= */
/* GC                                                                        */
/* ========================================================================= */

std::size_t RuntimeContext::collect() noexcept {
    heap_.markAll(roots_);
    std::size_t reclaimed = heap_.collect();
    stats_.collections++;
    return reclaimed;
}

void RuntimeContext::clear() noexcept {
    clearRoots();
    heap_.clear();
}

/* ========================================================================= */
/* Internal helpers                                                          */
/* ========================================================================= */

RuntimeContextStatus RuntimeContext::mapABIStatus(
    ABIStatus status) const noexcept {
    switch (status) {
        case ABIStatus::Ok:
            return RuntimeContextStatus::Ok;
        default:
            return RuntimeContextStatus::ABIError;
    }
}

RuntimeContextStatus RuntimeContext::mapHeapStatus(
    HeapStatus status) const noexcept {
    switch (status) {
        case HeapStatus::Ok:
            return RuntimeContextStatus::Ok;
        case HeapStatus::OutOfMemory:
            return RuntimeContextStatus::OutOfMemory;
        default:
            return RuntimeContextStatus::HeapError;
    }
}

} /* namespace runtime */
} /* namespace veyra */