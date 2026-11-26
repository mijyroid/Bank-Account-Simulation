#include "bank/Person.h"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <chrono>
#include <cstdio>

namespace bank {

namespace {

constexpr int kEarliestBirthYear = 1900;
constexpr std::size_t kMaxNameLength = 100;
constexpr std::size_t kMaxAddressLength = 200;

bool isSpace(char c) { return std::isspace(static_cast<unsigned char>(c)) != 0; }
bool isPrintable(char c) { return std::isprint(static_cast<unsigned char>(c)) != 0; }

std::string normalizeWhitespace(std::string_view text) {
    std::string out;
    out.reserve(text.size());
    bool pendingSpace = false;
    for (const char c : text) {
        if (isSpace(c)) {
            pendingSpace = !out.empty();
            continue;
        }
        if (pendingSpace) out += ' ';
        pendingSpace = false;
        out += c;
    }
    return out;
}

bool isValidText(std::string_view text, std::size_t maxLength) {
    return !text.empty() && text.size() <= maxLength &&
           std::all_of(text.begin(), text.end(), isPrintable);
}

} // namespace

bool Date::isValid() const {
    if (month < 1 || month > 12 || day < 1 || day > 31) return false;
    const std::chrono::year_month_day ymd{std::chrono::year{year},
                                          std::chrono::month{static_cast<unsigned>(month)},
                                          std::chrono::day{static_cast<unsigned>(day)}};
    return ymd.ok();
}

std::string Date::toString() const {
    char buffer[16];
    std::snprintf(buffer, sizeof buffer, "%02d/%02d/%04d", month, day, year);
    return buffer;
}

std::optional<Date> Date::parse(std::string_view text) {
    int parts[3] = {0, 0, 0};
    std::size_t found = 0;
    const char* p = text.data();
    const char* const end = text.data() + text.size();

    while (p < end && found < 3) {
        while (p < end && (isSpace(*p) || *p == '/' || *p == '-')) ++p; // separators
        if (p == end) break;
        const auto [next, ec] = std::from_chars(p, end, parts[found]);
        if (ec != std::errc{} || next == p) return std::nullopt;
        p = next;
        ++found;
    }
    while (p < end && isSpace(*p)) ++p;
    if (found != 3 || p != end) return std::nullopt; // wrong count or trailing junk

    const Date date{parts[2], parts[0], parts[1]};
    if (!date.isValid()) return std::nullopt;
    return date;
}

Date Date::today() {
    const auto now = std::chrono::floor<std::chrono::days>(std::chrono::system_clock::now());
    const std::chrono::year_month_day ymd{now};
    return Date{static_cast<int>(ymd.year()), static_cast<int>(static_cast<unsigned>(ymd.month())),
                static_cast<int>(static_cast<unsigned>(ymd.day()))};
}

Person makePerson(std::string_view name, Date dateOfBirth, std::string_view address) {
    return Person{normalizeWhitespace(name), dateOfBirth, normalizeWhitespace(address)};
}

Status validateName(std::string_view name) {
    return isValidText(name, kMaxNameLength) ? Status::Ok : Status::InvalidName;
}

Status validateDateOfBirth(const Date& dob, const Date& today) {
    if (!dob.isValid() || dob.year < kEarliestBirthYear || dob.isAfter(today)) {
        return Status::InvalidDateOfBirth;
    }
    return Status::Ok;
}

Status validateAddress(std::string_view address) {
    return isValidText(address, kMaxAddressLength) ? Status::Ok : Status::InvalidAddress;
}

Status validate(const Person& person, const Date& today) {
    if (const Status s = validateName(person.name); s != Status::Ok) return s;
    if (const Status s = validateDateOfBirth(person.dateOfBirth, today); s != Status::Ok) return s;
    return validateAddress(person.address);
}

} // namespace bank
