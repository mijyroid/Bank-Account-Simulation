#pragma once

#include <stdexcept>
#include <string_view>
#include <utility>

namespace bank {

// Every way a banking operation can succeed or fail. Replaces the old magic
// return codes (0 / 1 / 2) whose meaning differed from function to function.
enum class Status {
    Ok,
    InvalidAmount,        // zero, negative, or unparseable amount
    InsufficientFunds,
    BalanceLimitExceeded, // deposit would push balance past Account::kMaxBalance
    AccountNotFound,
    AccountNotEmpty,      // cannot close an account that still holds money
    NoOwners,
    TooManyOwners,
    DuplicateOwner,
    OwnerNotFound,
    LastOwner,            // an account must always keep at least one owner
    InvalidName,
    InvalidDateOfBirth,
    InvalidAddress,
};

// Human-readable explanation, suitable for showing to a user.
[[nodiscard]] std::string_view describe(Status status);

// Either a value (on success) or the Status explaining why there is none.
// A minimal, portable stand-in for C++23 std::expected<T, Status>.
template <typename T>
class [[nodiscard]] Result {
public:
    Result(T value) : value_{std::move(value)}, status_{Status::Ok} {} // NOLINT: implicit by design
    Result(Status failure) : status_{failure} {                        // NOLINT: implicit by design
        if (failure == Status::Ok) throw std::logic_error("Result: failure status cannot be Ok");
    }

    [[nodiscard]] bool ok() const { return status_ == Status::Ok; }
    explicit operator bool() const { return ok(); }
    [[nodiscard]] Status status() const { return status_; }

    [[nodiscard]] const T& value() const {
        if (!ok()) throw std::logic_error("Result: value() called on a failed result");
        return value_;
    }

private:
    T value_{};
    Status status_;
};

} // namespace bank
