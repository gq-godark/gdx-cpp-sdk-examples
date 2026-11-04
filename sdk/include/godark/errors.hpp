#pragma once

#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string>

namespace godark {

class Error : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

class AuthenticationError : public Error {
public:
    using Error::Error;
};

class SessionError : public Error {
public:
    using Error::Error;
};

class OrderError : public Error {
public:
    std::optional<std::string> error_code;
    /** Catalog default English when `find_order_error` hits; distinct from log message. */
    std::optional<std::string> user_message;

    explicit OrderError(const std::string& message,
                        std::optional<std::string> code = std::nullopt,
                        std::optional<std::string> user_msg = std::nullopt)
        : Error(message), error_code(std::move(code)), user_message(std::move(user_msg)) {}
};

/// Get Order confirmed the place is absent. The code stays `ORDER_NOT_FOUND`,
/// so a caller that catches `OrderError` still matches. The caller may retry
/// the same client id.
class PlaceAbsent : public OrderError {
public:
    using OrderError::OrderError;
};

class ConnectionError : public Error {
public:
    using Error::Error;
};

/// REST reply with a non-2xx HTTP status. `what()` keeps the
/// `"<METHOD> <path> HTTP <status> body=..."` text of the former ConnectionError.
class HttpError : public ConnectionError {
public:
    HttpError(int status, const std::string& message,
              std::optional<std::int64_t> retry_after_ms = std::nullopt,
              std::optional<std::int64_t> edge_code = std::nullopt)
        : ConnectionError(message), status_(status), retry_after_ms_(retry_after_ms),
          edge_code_(edge_code) {}

    [[nodiscard]] int status() const noexcept { return status_; }

    /// The non-zero `code` from the edge's JSON error envelope (for example 1410
    /// or 2003). Empty when the body carries none.
    [[nodiscard]] std::optional<std::int64_t> edge_code() const noexcept { return edge_code_; }

    /// `Retry-After` on HTTP 429, in milliseconds. Empty when the header is absent.
    [[nodiscard]] std::optional<std::int64_t> retry_after_ms() const noexcept {
        return retry_after_ms_;
    }

private:
    int status_;
    std::optional<std::int64_t> retry_after_ms_;
    std::optional<std::int64_t> edge_code_;
};

class EncryptionError : public Error {
public:
    using Error::Error;
};

class TimeoutError : public Error {
public:
    using Error::Error;
};

/// Place timed out or the connection dropped before a definitive ack, and a
/// follow-up Get Order did not confirm whether the order exists.
/// Do not retry the place until a later Get Order resolves it.
class UnknownOutcome : public Error {
public:
    using Error::Error;
};

} // namespace godark
