#pragma once
#include "td/core/DiagnosticList.h"
#include "td/validation/ValidationContext.h"

namespace td::validation {

// Checks one kind of object and reports every problem it finds (not only the
// first one), so a developer can fix a config in one pass.
template <class T>
class IValidator {
public:
    virtual ~IValidator() = default;
    virtual td::core::DiagnosticList validate(const T& object,
                                              const ValidationContext& ctx) const = 0;
};

}  // namespace td::validation
