#ifndef VEYRA_RUNTIME_FUNCTIONOBJECT_H
#define VEYRA_RUNTIME_FUNCTIONOBJECT_H

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include "veyra/Runtime/Object.h"
#include "veyra/Runtime/Value.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace veyra {
namespace runtime {

class FunctionObject : public Object {
public:
    FunctionObject() noexcept;
    explicit FunctionObject(const std::string& name);
    explicit FunctionObject(std::string&& name);

    const std::string& getName() const noexcept;
    void setName(const std::string& name);
    void setName(std::string&& name);

    std::uint32_t getFunctionIndex() const noexcept;
    void setFunctionIndex(std::uint32_t function_index) noexcept;

    std::uint32_t getModuleId() const noexcept;
    void setModuleId(std::uint32_t module_id) noexcept;

    std::uint32_t getTypeId() const noexcept;
    void setTypeId(std::uint32_t type_id) noexcept;

    std::uint16_t getArity() const noexcept;
    void setArity(std::uint16_t arity) noexcept;

    bool isNative() const noexcept;
    void setNative(bool native) noexcept;

    std::uint64_t getNativeEntry() const noexcept;
    void setNativeEntry(std::uint64_t entry) noexcept;

    std::vector<Value>& capturedValues() noexcept;
    const std::vector<Value>& capturedValues() const noexcept;

    std::size_t getCaptureCount() const noexcept;
    bool hasCaptures() const noexcept;

    Value* getCapture(std::size_t index) noexcept;
    const Value* getCapture(std::size_t index) const noexcept;

    void addCapture(const Value& value);
    void addCapture(Value&& value);

    bool setCapture(std::size_t index, const Value& value) noexcept;
    bool setCapture(std::size_t index, Value&& value) noexcept;

    void clearCaptures() noexcept;

    void clearReferences() noexcept override;
    std::string describe() const override;

    bool isWellFormed() const noexcept;

private:
    void updateTrackedSize() noexcept;

private:
    std::string name_;
    std::uint32_t function_index_;
    std::uint32_t module_id_;
    std::uint16_t arity_;
    bool native_;
    std::uint64_t native_entry_;
    std::vector<Value> captured_values_;
};

} /* namespace runtime */
} /* namespace veyra */

#endif /* VEYRA_RUNTIME_FUNCTIONOBJECT_H */