#pragma once

#include <string>
#include <utility>

namespace hsa {

enum class ErrorCode {
    SchemaError,
    ConfigurationError,
    UnsupportedJointError,
    InputDataError,
    NumericalError,
    InternalError
};

struct Error {
    ErrorCode code{ErrorCode::InternalError};
    std::string message;
    std::string context;

    Error() = default;
    Error(ErrorCode c, std::string msg, std::string ctx = {})
        : code(c), message(std::move(msg)), context(std::move(ctx)) {}

    [[nodiscard]] std::string codeName() const {
        switch (code) {
        case ErrorCode::SchemaError: return "SchemaError";
        case ErrorCode::ConfigurationError: return "ConfigurationError";
        case ErrorCode::UnsupportedJointError: return "UnsupportedJointError";
        case ErrorCode::InputDataError: return "InputDataError";
        case ErrorCode::NumericalError: return "NumericalError";
        case ErrorCode::InternalError: return "InternalError";
        }
        return "InternalError";
    }

    [[nodiscard]] std::string toString() const {
        std::string out = codeName() + ": " + message;
        if (!context.empty()) out += " (" + context + ")";
        return out;
    }
};

inline Error makeError(ErrorCode code, std::string message, std::string context = {}) {
    return Error{code, std::move(message), std::move(context)};
}

} // namespace hsa
