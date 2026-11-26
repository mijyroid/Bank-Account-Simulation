#include "bank/Bank.h"

#include <utility>

namespace bank {

Result<AccountId> Bank::openAccount(std::vector<Person> owners, Money openingDeposit) {
    if (const Status s = Account::validateOwners(owners); s != Status::Ok) return s;
    if (openingDeposit.isNegative()) return Status::InvalidAmount;
    if (openingDeposit > Account::kMaxBalance) return Status::BalanceLimitExceeded;

    const AccountId id = nextId_++;
    accounts_.emplace(id, Account{id, std::move(owners), openingDeposit});
    return id;
}

Status Bank::closeAccount(AccountId id) {
    const auto it = accounts_.find(id);
    if (it == accounts_.end()) return Status::AccountNotFound;
    if (!it->second.balance().isZero()) return Status::AccountNotEmpty;
    accounts_.erase(it);
    return Status::Ok;
}

Status Bank::deposit(AccountId id, Money amount) {
    Account* account = findMutable(id);
    return account ? account->deposit(amount) : Status::AccountNotFound;
}

Status Bank::withdraw(AccountId id, Money amount) {
    Account* account = findMutable(id);
    return account ? account->withdraw(amount) : Status::AccountNotFound;
}

Status Bank::addOwner(AccountId id, const Person& owner) {
    Account* account = findMutable(id);
    return account ? account->addOwner(owner) : Status::AccountNotFound;
}

Status Bank::removeOwner(AccountId id, const Person& owner) {
    Account* account = findMutable(id);
    return account ? account->removeOwner(owner) : Status::AccountNotFound;
}

const Account* Bank::find(AccountId id) const {
    const auto it = accounts_.find(id);
    return it == accounts_.end() ? nullptr : &it->second;
}

Account* Bank::findMutable(AccountId id) {
    const auto it = accounts_.find(id);
    return it == accounts_.end() ? nullptr : &it->second;
}

} // namespace bank
