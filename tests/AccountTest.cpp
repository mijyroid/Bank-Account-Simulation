#include "bank/Account.h"

#include <gtest/gtest.h>

#include <limits>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

using bank::Account;
using bank::Money;
using bank::Person;
using bank::Status;

namespace {

Person ann() { return bank::makePerson("Ann Lee", {1990, 1, 2}, "1 Main St"); }
Person bob() { return bank::makePerson("Bob Ray", {1985, 6, 30}, "9 Elm Ave"); }
Money dollars(Money::Cents d) { return Money::fromCents(d * 100); }

Account makeAccount(Money opening = dollars(100)) { return Account{1000, {ann()}, opening}; }

} // namespace

TEST(Account, ConstructorEnforcesInvariants) {
    EXPECT_THROW((Account{1, {}, dollars(1)}), std::invalid_argument);
    EXPECT_THROW((Account{1, {ann(), ann()}, dollars(1)}), std::invalid_argument);
    EXPECT_THROW((Account{1, {ann()}, Money::fromCents(-1)}), std::invalid_argument);
    EXPECT_THROW((Account{1, {ann()}, Account::kMaxBalance + Money::fromCents(1)}),
                 std::invalid_argument);
    EXPECT_NO_THROW((Account{1, {ann()}, Money{}}));
}

TEST(AccountDeposit, AddsPositiveAmounts) {
    Account a = makeAccount();
    EXPECT_EQ(a.deposit(*Money::parse("25.50")), Status::Ok);
    EXPECT_EQ(a.balance(), *Money::parse("125.50"));
}

TEST(AccountDeposit, RejectsZeroAndNegative) {
    Account a = makeAccount();
    EXPECT_EQ(a.deposit(Money{}), Status::InvalidAmount);
    EXPECT_EQ(a.deposit(Money::fromCents(-500)), Status::InvalidAmount);
    EXPECT_EQ(a.balance(), dollars(100));
}

TEST(AccountDeposit, EnforcesBalanceLimitWithoutOverflow) {
    Account a = makeAccount(Account::kMaxBalance - Money::fromCents(1));
    EXPECT_EQ(a.deposit(Money::fromCents(1)), Status::Ok);
    EXPECT_EQ(a.deposit(Money::fromCents(1)), Status::BalanceLimitExceeded);
    EXPECT_EQ(a.deposit(Money::fromCents(std::numeric_limits<Money::Cents>::max())),
              Status::BalanceLimitExceeded);
    EXPECT_EQ(a.balance(), Account::kMaxBalance);
}

TEST(AccountWithdraw, SubtractsAndAllowsEmptyingTheAccount) {
    Account a = makeAccount();
    EXPECT_EQ(a.withdraw(dollars(40)), Status::Ok);
    EXPECT_EQ(a.withdraw(dollars(60)), Status::Ok);
    EXPECT_TRUE(a.balance().isZero());
}

TEST(AccountWithdraw, RejectsOverdraftAndBadAmounts) {
    Account a = makeAccount();
    EXPECT_EQ(a.withdraw(dollars(100) + Money::fromCents(1)), Status::InsufficientFunds);
    EXPECT_EQ(a.withdraw(Money{}), Status::InvalidAmount);
    EXPECT_EQ(a.withdraw(Money::fromCents(-1)), Status::InvalidAmount);
    EXPECT_EQ(a.balance(), dollars(100));
}

TEST(AccountOwners, AddAndRemove) {
    Account a = makeAccount();
    EXPECT_EQ(a.addOwner(bob()), Status::Ok);
    ASSERT_EQ(a.owners().size(), 2u);
    EXPECT_EQ(a.removeOwner(ann()), Status::Ok);
    ASSERT_EQ(a.owners().size(), 1u);
    EXPECT_EQ(a.owners().front(), bob());
}

TEST(AccountOwners, RejectsDuplicatesInvalidAndUnknownOwners) {
    Account a = makeAccount();
    EXPECT_EQ(a.addOwner(ann()), Status::DuplicateOwner);
    EXPECT_EQ(a.addOwner(bank::makePerson("", {1990, 1, 1}, "x")), Status::InvalidName);
    EXPECT_EQ(a.removeOwner(bob()), Status::OwnerNotFound);
}

TEST(AccountOwners, NeverRemovesTheLastOwner) {
    Account a = makeAccount();
    EXPECT_EQ(a.removeOwner(ann()), Status::LastOwner);
    EXPECT_EQ(a.owners().size(), 1u);
}

TEST(AccountOwners, CapsNumberOfOwners) {
    Account a = makeAccount();
    for (std::size_t i = 1; i < Account::kMaxOwners; ++i) {
        ASSERT_EQ(a.addOwner(bank::makePerson("Owner " + std::to_string(i), {1990, 1, 1}, "x")),
                  Status::Ok);
    }
    EXPECT_EQ(a.addOwner(bob()), Status::TooManyOwners);
}

// Regression: the original class owned a raw Person* with no copy constructor,
// so a copy shared the same array and both destructors called delete[] on it.
// With std::vector, copies are independent. Run under AddressSanitizer to
// prove there is no double free.
TEST(AccountCopy, CopiesAreIndependentAndSafe) {
    static_assert(std::is_copy_constructible_v<Account>);
    Account original = makeAccount();
    {
        Account copy = original; // NOLINT(performance-unnecessary-copy-initialization)
        EXPECT_EQ(copy.addOwner(bob()), Status::Ok);
        EXPECT_EQ(copy.deposit(dollars(1)), Status::Ok);
        EXPECT_EQ(copy.owners().size(), 2u);
    } // copy destroyed here
    EXPECT_EQ(original.owners().size(), 1u);
    EXPECT_EQ(original.balance(), dollars(100));
    EXPECT_EQ(original.owners().front(), ann());
}
