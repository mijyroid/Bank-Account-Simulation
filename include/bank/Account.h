#pragma once

#include "bank/Money.h"
#include "bank/Person.h"
#include "bank/Status.h"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace bank {

using AccountId = std::int64_t;

// A bank account with one or more owners.
//
// Invariants (always true for any Account object):
//   * at least one owner, at most kMaxOwners, all valid, no duplicates
//   * 0 <= balance <= kMaxBalance
//
// Owners are held in a std::vector, so copying, moving and destroying an
// Account are all handled automatically and safely ("Rule of Zero"). The
// original version managed a raw Person* by hand without a copy constructor,
// so any copy of an Account led to a double delete[].
class Account {
public:
    static constexpr std::size_t kMaxOwners = 10;
    static constexpr Money kMaxBalance = Money::fromCents(100'000'000'000'000); // $1 trillion

    // Throws std::invalid_argument if the invariants above would be violated.
    // Prefer Bank::openAccount(), which reports problems as a Status instead.
    Account(AccountId id, std::vector<Person> owners, Money openingBalance);

    [[nodiscard]] AccountId id() const { return id_; }
    [[nodiscard]] Money balance() const { return balance_; }
    [[nodiscard]] const std::vector<Person>& owners() const { return owners_; }

    [[nodiscard]] Status deposit(Money amount);
    [[nodiscard]] Status withdraw(Money amount);
    [[nodiscard]] Status addOwner(const Person& owner);
    [[nodiscard]] Status removeOwner(const Person& owner);

    // Checks whether a set of owners could form a valid account.
    [[nodiscard]] static Status validateOwners(const std::vector<Person>& owners);

private:
    [[nodiscard]] bool hasOwner(const Person& person) const;

    AccountId id_;
    std::vector<Person> owners_;
    Money balance_;
};

} // namespace bank
