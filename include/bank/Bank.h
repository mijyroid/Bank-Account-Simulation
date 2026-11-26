#pragma once

#include "bank/Account.h"
#include "bank/Money.h"
#include "bank/Person.h"
#include "bank/Status.h"

#include <cstddef>
#include <map>
#include <vector>

namespace bank {

// The set of all accounts, and the single entry point for changing them.
//
// Front ends (the CLI today, the REST API later) talk only to Bank, never to
// Account directly, so every business rule is enforced in one place. Accounts
// are kept in a std::map: unlimited in number (the old version capped it at
// 4), O(log n) lookup by account number, and always listed in order.
class Bank {
public:
    static constexpr AccountId kFirstAccountId = 1000;

    Bank() = default;

    // Opens a new account. Account numbers start at 1000 and are never reused,
    // even after an account is closed.
    [[nodiscard]] Result<AccountId> openAccount(std::vector<Person> owners, Money openingDeposit);

    // Closes an account. Refused while the account still holds money, so funds
    // can never silently disappear.
    [[nodiscard]] Status closeAccount(AccountId id);

    [[nodiscard]] Status deposit(AccountId id, Money amount);
    [[nodiscard]] Status withdraw(AccountId id, Money amount);
    [[nodiscard]] Status addOwner(AccountId id, const Person& owner);
    [[nodiscard]] Status removeOwner(AccountId id, const Person& owner);

    // Returns nullptr if there is no such account.
    [[nodiscard]] const Account* find(AccountId id) const;
    [[nodiscard]] const std::map<AccountId, Account>& accounts() const { return accounts_; }
    [[nodiscard]] std::size_t size() const { return accounts_.size(); }

private:
    [[nodiscard]] Account* findMutable(AccountId id);

    std::map<AccountId, Account> accounts_;
    AccountId nextId_ = kFirstAccountId;
};

} // namespace bank
