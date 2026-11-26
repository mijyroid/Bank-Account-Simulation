#include "bank/Account.h"

#include <algorithm>
#include <stdexcept>
#include <string>
#include <utility>

namespace bank {

Account::Account(AccountId id, std::vector<Person> owners, Money openingBalance)
    : id_{id}, owners_{std::move(owners)}, balance_{openingBalance} {
    if (const Status s = validateOwners(owners_); s != Status::Ok) {
        throw std::invalid_argument(std::string{describe(s)});
    }
    if (balance_.isNegative() || balance_ > kMaxBalance) {
        throw std::invalid_argument("opening balance out of range");
    }
}

Status Account::validateOwners(const std::vector<Person>& owners) {
    if (owners.empty()) return Status::NoOwners;
    if (owners.size() > kMaxOwners) return Status::TooManyOwners;
    for (std::size_t i = 0; i < owners.size(); ++i) {
        if (const Status s = validate(owners[i]); s != Status::Ok) return s;
        for (std::size_t j = 0; j < i; ++j) {
            if (owners[i] == owners[j]) return Status::DuplicateOwner;
        }
    }
    return Status::Ok;
}

Status Account::deposit(Money amount) {
    if (!amount.isPositive()) return Status::InvalidAmount;
    // Written as a subtraction so the check itself can never overflow.
    if (amount > kMaxBalance - balance_) return Status::BalanceLimitExceeded;
    balance_ = balance_ + amount;
    return Status::Ok;
}

Status Account::withdraw(Money amount) {
    if (!amount.isPositive()) return Status::InvalidAmount;
    if (amount > balance_) return Status::InsufficientFunds;
    balance_ = balance_ - amount;
    return Status::Ok;
}

Status Account::addOwner(const Person& owner) {
    if (const Status s = validate(owner); s != Status::Ok) return s;
    if (hasOwner(owner)) return Status::DuplicateOwner;
    if (owners_.size() >= kMaxOwners) return Status::TooManyOwners;
    owners_.push_back(owner);
    return Status::Ok;
}

Status Account::removeOwner(const Person& owner) {
    const auto it = std::find(owners_.begin(), owners_.end(), owner);
    if (it == owners_.end()) return Status::OwnerNotFound;
    if (owners_.size() == 1) return Status::LastOwner;
    owners_.erase(it);
    return Status::Ok;
}

bool Account::hasOwner(const Person& person) const {
    return std::find(owners_.begin(), owners_.end(), person) != owners_.end();
}

} // namespace bank
