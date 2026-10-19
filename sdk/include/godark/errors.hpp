#pragma once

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

class ConnectionError : public Error {
public:
    using Error::Error;
};

/// REST reply with a non-2xx HTTP status. `what()` keeps the
/// `"<METHOD> <path> HTTP <status> body=..."` text of the former ConnectionError.
class HttpError : public ConnectionError {
public:
    HttpError(int status, const std::string& message)
        : ConnectionError(message), status_(status) {}

    [[nodiscard]] int status() const noexcept { return status_; }

private:
    int status_;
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
