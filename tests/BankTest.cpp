#include "bank/Bank.h"

#include <gtest/gtest.h>

using bank::AccountId;
using bank::Bank;
using bank::Money;
using bank::Person;
using bank::Status;

namespace {

Person ann() { return bank::makePerson("Ann Lee", {1990, 1, 2}, "1 Main St"); }
Person bob() { return bank::makePerson("Bob Ray", {1985, 6, 30}, "9 Elm Ave"); }
Money dollars(Money::Cents d) { return Money::fromCents(d * 100); }

AccountId open(Bank& bank, Money opening = dollars(100)) {
    const auto result = bank.openAccount({ann()}, opening);
    EXPECT_TRUE(result.ok());
    return result.value();
}

} // namespace

TEST(BankOpen, AssignsSequentialIdsStartingAt1000) {
    Bank bank;
    EXPECT_EQ(open(bank), 1000);
    EXPECT_EQ(open(bank), 1001);
    EXPECT_EQ(open(bank), 1002);
}

// Regression: the original kept a fixed array and refused a fifth account.
TEST(BankOpen, HasNoFixedAccountLimit) {
    Bank bank;
    for (int i = 0; i < 500; ++i) open(bank);
    EXPECT_EQ(bank.size(), 500u);
}

// Regression: a negative owner count crashed with a bad new[]; a negative
// opening deposit was silently accepted.
TEST(BankOpen, RejectsInvalidRequests) {
    Bank bank;
    EXPECT_EQ(bank.openAccount({}, dollars(10)).status(), Status::NoOwners);
    EXPECT_EQ(bank.openAccount({ann(), ann()}, dollars(10)).status(), Status::DuplicateOwner);
    EXPECT_EQ(bank.openAccount({ann()}, Money::fromCents(-1)).status(), Status::InvalidAmount);
    EXPECT_EQ(bank.openAccount({ann()}, bank::Account::kMaxBalance + Money::fromCents(1)).status(),
              Status::BalanceLimitExceeded);
    EXPECT_EQ(bank.size(), 0u);
}

TEST(BankOpen, AllowsZeroOpeningDepositAndJointOwners) {
    Bank bank;
    const auto result = bank.openAccount({ann(), bob()}, Money{});
    ASSERT_TRUE(result.ok());
    EXPECT_EQ(bank.find(result.value())->owners().size(), 2u);
}

TEST(BankClose, IdsAreNeverReused) {
    Bank bank;
    const AccountId first = open(bank, Money{});
    EXPECT_EQ(bank.closeAccount(first), Status::Ok);
    EXPECT_EQ(bank.find(first), nullptr);
    EXPECT_EQ(open(bank), first + 1);
}

TEST(BankClose, RefusesToCloseAccountWithMoney) {
    Bank bank;
    const AccountId id = open(bank, dollars(5));
    EXPECT_EQ(bank.closeAccount(id), Status::AccountNotEmpty);
    EXPECT_EQ(bank.withdraw(id, dollars(5)), Status::Ok);
    EXPECT_EQ(bank.closeAccount(id), Status::Ok);
}

TEST(BankOperations, ReportUnknownAccounts) {
    Bank bank;
    EXPECT_EQ(bank.deposit(4242, dollars(1)), Status::AccountNotFound);
    EXPECT_EQ(bank.withdraw(4242, dollars(1)), Status::AccountNotFound);
    EXPECT_EQ(bank.addOwner(4242, ann()), Status::AccountNotFound);
    EXPECT_EQ(bank.removeOwner(4242, ann()), Status::AccountNotFound);
    EXPECT_EQ(bank.closeAccount(4242), Status::AccountNotFound);
    EXPECT_EQ(bank.find(4242), nullptr);
}

TEST(BankOperations, RouteToTheRightAccount) {
    Bank bank;
    const AccountId a = open(bank, dollars(10));
    const AccountId b = open(bank, dollars(10));
    EXPECT_EQ(bank.deposit(a, dollars(5)), Status::Ok);
    EXPECT_EQ(bank.withdraw(b, dollars(3)), Status::Ok);
    EXPECT_EQ(bank.find(a)->balance(), dollars(15));
    EXPECT_EQ(bank.find(b)->balance(), dollars(7));
}

TEST(BankAccounts, AreListedInAccountNumberOrder) {
    Bank bank;
    for (int i = 0; i < 5; ++i) open(bank, Money{});
    EXPECT_EQ(bank.closeAccount(1002), Status::Ok);
    AccountId previous = 0;
    for (const auto& [id, account] : bank.accounts()) {
        EXPECT_GT(id, previous);
        EXPECT_EQ(id, account.id());
        previous = id;
    }
}

TEST(Result, ValueOnFailureThrows) {
    const bank::Result<AccountId> failed{Status::AccountNotFound};
    EXPECT_FALSE(failed.ok());
    EXPECT_THROW((void)failed.value(), std::logic_error);
    EXPECT_THROW([[maybe_unused]] bank::Result<AccountId> bad{Status::Ok}, std::logic_error);
}
