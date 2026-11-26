#include "bank/Money.h"

#include <algorithm>
#include <cctype>

namespace bank {

namespace {

constexpr std::size_t kMaxDollarDigits = 13; // up to $9,999,999,999,999.99

bool allDigits(std::string_view s) {
    return std::all_of(s.begin(), s.end(),
                       [](unsigned char c) { return std::isdigit(c) != 0; });
}

std::string_view trim(std::string_view s) {
    const auto isSpace = [](unsigned char c) { return std::isspace(c) != 0; };
    while (!s.empty() && isSpace(static_cast<unsigned char>(s.front()))) s.remove_prefix(1);
    while (!s.empty() && isSpace(static_cast<unsigned char>(s.back()))) s.remove_suffix(1);
    return s;
}

Money::Cents digitsToInt(std::string_view digits) {
    Money::Cents value = 0;
    for (const char c : digits) value = value * 10 + (c - '0');
    return value;
}

} // namespace

std::optional<Money> Money::parse(std::string_view text) {
    text = trim(text);
    if (!text.empty() && text.front() == '$') text.remove_prefix(1);
    if (text.empty()) return std::nullopt;

    const auto dot = text.find('.');
    const std::string_view whole = text.substr(0, dot);
    const std::string_view frac =
        dot == std::string_view::npos ? std::string_view{} : text.substr(dot + 1);

    if (dot != std::string_view::npos && frac.empty()) return std::nullopt; // "12."
    if (whole.empty() && frac.empty()) return std::nullopt;
    if (frac.size() > 2) return std::nullopt;            // sub-cent amounts
    if (whole.size() > kMaxDollarDigits) return std::nullopt;
    if (!allDigits(whole) || !allDigits(frac)) return std::nullopt;

    Cents cents = digitsToInt(whole) * 100;
    if (frac.size() == 1) cents += digitsToInt(frac) * 10; // "12.5" -> 1250
    if (frac.size() == 2) cents += digitsToInt(frac);
    return Money{cents};
}

std::string Money::toString() const {
    // Work with the magnitude as unsigned so INT64_MIN cannot overflow.
    const bool negative = cents_ < 0;
    const auto magnitude = negative ? 0ULL - static_cast<unsigned long long>(cents_)
                                    : static_cast<unsigned long long>(cents_);

    const std::string dollars = std::to_string(magnitude / 100);
    std::string grouped;
    grouped.reserve(dollars.size() + dollars.size() / 3);
    for (std::size_t i = 0; i < dollars.size(); ++i) {
        if (i > 0 && (dollars.size() - i) % 3 == 0) grouped += ',';
        grouped += dollars[i];
    }

    const auto remainder = magnitude % 100;
    std::string out = negative ? "-$" : "$";
    out += grouped;
    out += '.';
    out += static_cast<char>('0' + remainder / 10);
    out += static_cast<char>('0' + remainder % 10);
    return out;
}

} // namespace bank
