#ifndef VEYRA_RUNTIME_ENUMOBJECT_H
#define VEYRA_RUNTIME_ENUMOBJECT_H

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include "veyra/Runtime/Object.h"
#include "veyra/Runtime/Value.h"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace veyra {
namespace runtime {

class EnumObject : public Object {
public:
    EnumObject() noexcept;
    explicit EnumObject(std::uint32_t enum_type_id) noexcept;
    EnumObject(
        std::uint32_t enum_type_id,
        std::uint32_t variant_tag,
        std::size_t payload_size);

    std::uint32_t getEnumTypeId() const noexcept;
    void setEnumTypeId(std::uint32_t type_id) noexcept;

    std::uint32_t getVariantTag() const noexcept;
    void setVariantTag(std::uint32_t tag) noexcept;

    std::vector<Value>& payload() noexcept;
    const std::vector<Value>& payload() const noexcept;

    std::size_t payloadSize() const noexcept;
    bool hasPayload() const noexcept;

    Value* getPayloadValue(std::size_t index) noexcept;
    const Value* getPayloadValue(std::size_t index) const noexcept;

    bool setPayloadValue(std::size_t index, const Value& value) noexcept;
    bool setPayloadValue(std::size_t index, Value&& value) noexcept;

    void resizePayload(std::size_t new_size);
    void clearPayload() noexcept;

    void clearReferences() noexcept override;
    std::string describe() const override;

    bool isWellFormed() const noexcept;

private:
    void updateTrackedSize() noexcept;

private:
    std::uint32_t enum_type_id_;
    std::uint32_t variant_tag_;
    std::vector<Value> payload_;
};

} /* namespace runtime */
} /* namespace veyra */

#endif /* VEYRA_RUNTIME_ENUMOBJECT_H */