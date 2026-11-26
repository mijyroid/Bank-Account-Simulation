#pragma once

#include "bank/Status.h"

#include <compare>
#include <optional>
#include <string>
#include <string_view>

namespace bank {

// A calendar date. Construct freely; call isValid() / isInFuture() to check.
struct Date {
    int year = 0;
    int month = 0;
    int day = 0;

    // True for real calendar dates (handles month lengths and leap years).
    [[nodiscard]] bool isValid() const;
    [[nodiscard]] bool isAfter(const Date& other) const { return *this > other; }

    // Formats as MM/DD/YYYY.
    [[nodiscard]] std::string toString() const;

    // Parses "MM/DD/YYYY", "MM-DD-YYYY" or "MM DD YYYY". Returns nullopt if the
    // text is malformed or the date does not exist (e.g. 02/30/2001).
    static std::optional<Date> parse(std::string_view text);

    // Today's date in UTC.
    static Date today();

    auto operator<=>(const Date&) const = default;
};

// An account owner.
struct Person {
    std::string name;
    Date dateOfBirth;
    std::string address;

    bool operator==(const Person&) const = default;
};

// Builds a Person with surrounding whitespace trimmed and internal runs of
// whitespace collapsed, so "  Joyce   Smith " and "Joyce Smith" match.
[[nodiscard]] Person makePerson(std::string_view name, Date dateOfBirth, std::string_view address);

// Field-level rules, so front ends can point at the exact field that is wrong.
[[nodiscard]] Status validateName(std::string_view name);
[[nodiscard]] Status validateDateOfBirth(const Date& dob, const Date& today = Date::today());
[[nodiscard]] Status validateAddress(std::string_view address);

// Checks every rule for an owner. Returns Status::Ok if valid.
[[nodiscard]] Status validate(const Person& person, const Date& today = Date::today());

} // namespace bank
