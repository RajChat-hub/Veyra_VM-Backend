#ifndef VEYRA_RUNTIME_ARRAYOBJECT_H
#define VEYRA_RUNTIME_ARRAYOBJECT_H

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include "veyra/Runtime/Object.h"
#include "veyra/Runtime/Value.h"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace veyra {
namespace runtime {

class ArrayObject : public Object {
public:
    ArrayObject() noexcept;
    explicit ArrayObject(std::uint32_t element_type_id) noexcept;
    ArrayObject(std::uint32_t element_type_id, std::size_t initial_size);

    std::uint32_t getElementTypeId() const noexcept;
    void setElementTypeId(std::uint32_t type_id) noexcept;

    std::vector<Value>& elements() noexcept;
    const std::vector<Value>& elements() const noexcept;

    std::size_t size() const noexcept;
    bool empty() const noexcept;

    Value* data() noexcept;
    const Value* data() const noexcept;

    Value* get(std::size_t index) noexcept;
    const Value* get(std::size_t index) const noexcept;

    bool set(std::size_t index, const Value& value) noexcept;
    bool set(std::size_t index, Value&& value) noexcept;

    void pushBack(const Value& value);
    void pushBack(Value&& value);

    bool popBack() noexcept;

    void resize(std::size_t new_size);
    void reserve(std::size_t capacity);
    std::size_t capacity() const noexcept;

    void clear() noexcept;

    void clearReferences() noexcept override;
    std::string describe() const override;

    bool isWellFormed() const noexcept;

private:
    void updateTrackedSize() noexcept;

private:
    std::uint32_t element_type_id_;
    std::vector<Value> elements_;
};

} /* namespace runtime */
} /* namespace veyra */

#endif /* VEYRA_RUNTIME_ARRAYOBJECT_H */