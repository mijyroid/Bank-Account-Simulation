#pragma once

#include <compare>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace bank {

// An exact amount of money, stored as a whole number of cents.
//
// Why not double? Binary floating point cannot represent most decimal
// fractions exactly: 0.10 + 0.20 is 0.30000000000000004. Over thousands of
// transactions those errors accumulate, so financial systems store integer
// minor units instead. All arithmetic here is exact.
class Money {
public:
    using Cents = std::int64_t;

    constexpr Money() = default;

    static constexpr Money fromCents(Cents cents) { return Money{cents}; }

    // Parses a user-entered, non-negative amount such as "12", "12.5",
    // "12.50", ".99" or "$1250.00". Rejects signs, exponents, thousands
    // separators, more than two decimal places, trailing junk, and values
    // too large to store. Never goes through floating point.
    static std::optional<Money> parse(std::string_view text);

    [[nodiscard]] constexpr Cents cents() const { return cents_; }
    [[nodiscard]] constexpr bool isPositive() const { return cents_ > 0; }
    [[nodiscard]] constexpr bool isNegative() const { return cents_ < 0; }
    [[nodiscard]] constexpr bool isZero() const { return cents_ == 0; }

    // Formats as "$1,234.56" (or "-$1,234.56").
    [[nodiscard]] std::string toString() const;

    // Callers are responsible for range checks (see Account::kMaxBalance);
    // with the limits enforced by Account these can never overflow.
    constexpr Money operator+(Money other) const { return Money{cents_ + other.cents_}; }
    constexpr Money operator-(Money other) const { return Money{cents_ - other.cents_}; }

    constexpr auto operator<=>(const Money&) const = default;

private:
    constexpr explicit Money(Cents cents) : cents_{cents} {}
    Cents cents_ = 0;
};

} // namespace bank
