#pragma once

#include "hsa/error.hpp"

#include <optional>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <variant>

namespace hsa {

template <typename T>
class Result {
    static_assert(!std::is_reference_v<T>, "Result<T> cannot hold references");
    static_assert(!std::is_void_v<T>, "Use the Result<void> specialisation");

public:
    Result(T value) : data_(std::move(value)) {}
    Result(Error error) : data_(std::move(error)) {}

    static Result success(T value) { return Result(std::move(value)); }
    static Result failure(Error error) { return Result(std::move(error)); }

    [[nodiscard]] bool hasValue() const { return std::holds_alternative<T>(data_); }
    [[nodiscard]] explicit operator bool() const { return hasValue(); }

    [[nodiscard]] const T& value() const {
        if (!hasValue()) throw std::logic_error("Result::value() on error: " + error().toString());
        return std::get<T>(data_);
    }
    [[nodiscard]] T& value() {
        if (!hasValue()) throw std::logic_error("Result::value() on error: " + error().toString());
        return std::get<T>(data_);
    }
    [[nodiscard]] const Error& error() const {
        if (hasValue()) throw std::logic_error("Result::error() on success");
        return std::get<Error>(data_);
    }
    [[nodiscard]] Error& error() {
        if (hasValue()) throw std::logic_error("Result::error() on success");
        return std::get<Error>(data_);
    }

    [[nodiscard]] T valueOr(T fallback) const {
        return hasValue() ? std::get<T>(data_) : std::move(fallback);
    }

    template <typename F>
    auto map(F&& f) const -> Result<std::invoke_result_t<F, const T&>> {
        using U = std::invoke_result_t<F, const T&>;
        if (hasValue()) return Result<U>::success(f(std::get<T>(data_)));
        return Result<U>::failure(error());
    }

private:
    std::variant<T, Error> data_;
};

// Specialisation for operations that only report success or failure.
template <>
class Result<void> {
public:
    Result() = default;
    Result(Error error) : error_(std::move(error)) {}

    static Result success() { return Result{}; }
    static Result failure(Error error) { return Result(std::move(error)); }

    [[nodiscard]] bool hasValue() const { return !error_.has_value(); }
    [[nodiscard]] explicit operator bool() const { return hasValue(); }

    [[nodiscard]] const Error& error() const {
        if (!error_.has_value()) throw std::logic_error("Result<void>::error() on success");
        return *error_;
    }
    [[nodiscard]] Error& error() {
        if (!error_.has_value()) throw std::logic_error("Result<void>::error() on success");
        return *error_;
    }

private:
    std::optional<Error> error_;
};

using VoidResult = Result<void>;

inline VoidResult success() { return VoidResult::success(); }
inline VoidResult failure(Error error) { return VoidResult::failure(std::move(error)); }

template <typename T>
Result<T> ok(T value) {
    return Result<T>::success(std::move(value));
}

inline Result<void> ok() {
    return Result<void>::success();
}

template <typename T>
Result<T> fail(ErrorCode code, std::string message, std::string context = {}) {
    return Result<T>::failure(Error{code, std::move(message), std::move(context)});
}

} // namespace hsa
