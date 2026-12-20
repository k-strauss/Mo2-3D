#pragma once
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <variant>
namespace mo2 {
enum class ErrorCode { None, InvalidArgument, NotFound, ParseError, IoError, Internal };
struct Error {
    ErrorCode code{ErrorCode::None};
    std::string message;
    std::string context;
    explicit operator bool() const noexcept { return code != ErrorCode::None; }
};
template <typename T> class Result {
public:
    Result(T value) : data_(std::in_place_index<0>, std::move(value)) {}
    Result(Error error) : data_(std::in_place_index<1>, std::move(error)) {}
    bool has_value() const noexcept { return data_.index() == 0; }
    explicit operator bool() const noexcept { return has_value(); }
    T& value() & { return std::get<0>(data_); }
    const T& value() const& { return std::get<0>(data_); }
    T&& value() && { return std::get<0>(std::move(data_)); }
    Error& error() & { return std::get<1>(data_); }
    const Error& error() const& { return std::get<1>(data_); }
private:
    std::variant<T, Error> data_;
};
template <> class Result<void> {
public:
    Result() = default;
    Result(Error error) : error_(std::move(error)) {}
    bool has_value() const noexcept { return !error_.has_value(); }
    explicit operator bool() const noexcept { return has_value(); }
    const Error& error() const& { return error_.value(); }
private:
    std::optional<Error> error_;
};
} // namespace mo2
