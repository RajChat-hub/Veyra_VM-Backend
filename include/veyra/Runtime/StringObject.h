#ifndef VEYRA_RUNTIME_STRINGOBJECT_H
#define VEYRA_RUNTIME_STRINGOBJECT_H

/* Copyright (C) Rajdeep Chatterjee / SalesAutoMate(TM), 2025-2026 */

#include "veyra/Runtime/Object.h"

#include <cstddef>
#include <cstdint>
#include <string>

namespace veyra {
namespace runtime {

class StringObject : public Object {
public:
    StringObject() noexcept;
    explicit StringObject(const std::string& value);
    explicit StringObject(std::string&& value);

    const std::string& getValue() const noexcept;
    void setValue(const std::string& value);
    void setValue(std::string&& value);

    const char* data() const noexcept;
    std::size_t length() const noexcept;
    bool empty() const noexcept;

    void clear() noexcept;

    void clearReferences() noexcept override;
    std::string describe() const override;

    bool isWellFormed() const noexcept;

private:
    std::string value_;
};

} /* namespace runtime */
} /* namespace veyra */

#endif /* VEYRA_RUNTIME_STRINGOBJECT_H */