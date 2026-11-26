// End-to-end tests: drive the real menu with scripted keyboard input and check
// both what the user sees and the resulting state of the bank.

#include "Cli.h"

#include <gtest/gtest.h>

#include <sstream>
#include <string>

using bank::Bank;
using bank::Money;

namespace {

struct Session {
    Bank bank;
    std::string output;
    int exitCode = -1;
};

Session run(const std::string& input) {
    Session s;
    std::istringstream in{input};
    std::ostringstream out;
    s.exitCode = bank::cli::Cli{s.bank, in, out}.run();
    s.output = out.str();
    return s;
}

bool contains(const std::string& haystack, const std::string& needle) {
    return haystack.find(needle) != std::string::npos;
}

// Menu input that creates account #1000 owned by Ann Lee with $50.00.
const std::string kCreateAnn = "1\n1\nAnn Lee\n01/02/1990\n1 Main St\n50\n";

} // namespace

TEST(Cli, CreateDepositWithdrawDisplay) {
    const Session s = run(kCreateAnn + "2\n1000\n25.50\n3\n1000\n10\n4\n8\n");
    EXPECT_EQ(s.exitCode, 0);
    EXPECT_TRUE(contains(s.output, "Account #1000 created with a balance of $50.00"));
    EXPECT_TRUE(contains(s.output, "New balance is $75.50"));
    EXPECT_TRUE(contains(s.output, "New balance is $65.50"));
    EXPECT_TRUE(contains(s.output, "Owner 1: Ann Lee (DOB 01/02/1990)"));
    EXPECT_TRUE(contains(s.output, "Goodbye!"));
}

// Regression: Add Owner read the name with `cin >> name`, so "Joyce Smith"
// put "Smith" into the birth-month field, broke cin, and looped forever.
TEST(CliRegression, AddOwnerAcceptsNamesWithSpaces) {
    const Session s = run(kCreateAnn + "6\n1000\nJoyce Smith\n04/15/2001\n9 Elm Ave\n8\n");
    EXPECT_EQ(s.exitCode, 0);
    const auto& owners = s.bank.find(1000)->owners();
    ASSERT_EQ(owners.size(), 2u);
    EXPECT_EQ(owners[1].name, "Joyce Smith");
    EXPECT_EQ(owners[1].address, "9 Elm Ave");
    EXPECT_EQ(owners[1].dateOfBirth, (bank::Date{2001, 4, 15}));
}

// Regression: a letter or out-of-range number at the menu ended the program.
TEST(CliRegression, InvalidMenuChoiceRepromptsInsteadOfQuitting) {
    const Session s = run("x\n9\n0\n\n4\n8\n");
    EXPECT_EQ(s.exitCode, 0);
    EXPECT_TRUE(contains(s.output, "Please enter a whole number from 1 to 8."));
    EXPECT_TRUE(contains(s.output, "No accounts on file.")); // option 4 still ran
    EXPECT_TRUE(contains(s.output, "Goodbye!"));
}

// Regression: a negative owner count crashed the program in new[].
TEST(CliRegression, InvalidOwnerCountIsRejected) {
    const Session s = run("1\n-1\n0\n99\nabc\n1\nAnn Lee\n01/02/1990\n1 Main St\n0\n8\n");
    EXPECT_TRUE(contains(s.output, "Please enter a whole number from 1 to 10."));
    EXPECT_EQ(s.bank.size(), 1u);
}

// Regression: negative opening deposits were accepted.
TEST(CliRegression, NegativeAndMalformedAmountsAreRejected) {
    const Session s = run("1\n1\nAnn Lee\n01/02/1990\n1 Main St\n-50\n12.345\nlots\n50\n"
                          "2\n1000\n0\n8\n");
    EXPECT_TRUE(contains(s.output, "Please enter a dollar amount"));
    EXPECT_TRUE(contains(s.output, "Amount must be greater than $0.00"));
    EXPECT_EQ(s.bank.find(1000)->balance(), Money::fromCents(5000));
}

// Regression: on end of input the old loop spun forever printing the menu.
TEST(CliRegression, EndOfInputExitsCleanlyFromAnyPrompt) {
    for (const std::string input : {"", "1\n", "1\n1\nAnn Lee\n", "2\n"}) {
        const Session s = run(input);
        EXPECT_EQ(s.exitCode, 0) << "input: " << input;
        EXPECT_TRUE(contains(s.output, "Input closed. Exiting.")) << "input: " << input;
        EXPECT_LT(s.output.size(), 4096u) << "output should be bounded, not an infinite loop";
    }
}

TEST(CliRegression, HandlesWindowsLineEndings) {
    const Session s = run("1\r\n1\r\nAnn Lee\r\n01/02/1990\r\n1 Main St\r\n50\r\n8\r\n");
    ASSERT_NE(s.bank.find(1000), nullptr);
    EXPECT_EQ(s.bank.find(1000)->owners()[0].name, "Ann Lee");
}

TEST(Cli, InvalidDatesAndBlankFieldsReprompt) {
    const Session s = run("1\n1\n   \nAnn Lee\n02/30/2001\n01/01/2999\n01/02/1990\n\n1 Main St\n0\n8\n");
    EXPECT_TRUE(contains(s.output, "Name must be"));
    EXPECT_TRUE(contains(s.output, "Please enter a real date"));
    EXPECT_TRUE(contains(s.output, "Date of birth must be"));
    EXPECT_TRUE(contains(s.output, "Address must be"));
    EXPECT_EQ(s.bank.size(), 1u);
}

TEST(Cli, DuplicateOwnerDuringCreationIsRejected) {
    const Session s = run("1\n2\nAnn Lee\n01/02/1990\n1 Main St\n"
                          "Ann Lee\n01/02/1990\n1 Main St\n"
                          "Bob Ray\n06/30/1985\n9 Elm Ave\n0\n8\n");
    EXPECT_TRUE(contains(s.output, "already an owner"));
    EXPECT_EQ(s.bank.find(1000)->owners().size(), 2u);
}

TEST(Cli, OverdraftShowsAvailableBalance) {
    const Session s = run(kCreateAnn + "3\n1000\n50.01\n8\n");
    EXPECT_TRUE(contains(s.output, "Insufficient funds"));
    EXPECT_TRUE(contains(s.output, "Available balance is $50.00"));
}

TEST(Cli, UnknownAccountIsReported) {
    const Session s = run("2\n4242\n3\nabc\n4242\n8\n");
    EXPECT_TRUE(contains(s.output, "No such account"));
}

TEST(Cli, RemoveOwnerByPickingFromList) {
    const Session s = run(kCreateAnn + "6\n1000\nJoyce Smith\n04/15/2001\n9 Elm Ave\n"
                                       "5\n1000\n3\n1\n8\n");
    EXPECT_TRUE(contains(s.output, "1) Ann Lee"));
    EXPECT_TRUE(contains(s.output, "2) Joyce Smith"));
    EXPECT_TRUE(contains(s.output, "Ann Lee removed from account #1000"));
    ASSERT_EQ(s.bank.find(1000)->owners().size(), 1u);
    EXPECT_EQ(s.bank.find(1000)->owners()[0].name, "Joyce Smith");
}

TEST(Cli, CannotRemoveOnlyOwner) {
    const Session s = run(kCreateAnn + "5\n1000\n8\n");
    EXPECT_TRUE(contains(s.output, "Cannot remove the only owner"));
}

TEST(Cli, CloseAccountRequiresZeroBalanceAndConfirmation) {
    const Session s = run(kCreateAnn + "7\n1000\n"          // refused: has $50
                          "3\n1000\n50\n"                    // empty it
                          "7\n1000\nmaybe\nn\n"              // cancelled
                          "7\n1000\ny\n4\n8\n");             // closed
    EXPECT_TRUE(contains(s.output, "withdraw all funds before closing"));
    EXPECT_TRUE(contains(s.output, "Please answer y or n."));
    EXPECT_TRUE(contains(s.output, "Cancelled."));
    EXPECT_TRUE(contains(s.output, "Account #1000 closed"));
    EXPECT_EQ(s.bank.size(), 0u);
}
