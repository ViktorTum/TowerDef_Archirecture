#pragma once
#include "td/core/DiagnosticList.h"
#include "td/validation/ValidationContext.h"

namespace td::validation {

template <class T>
class IValidator {
public:
    virtual ~IValidator() = default;
    virtual td::core::DiagnosticList validate(const T& object,
                                              const ValidationContext& ctx) const = 0;
};

}
