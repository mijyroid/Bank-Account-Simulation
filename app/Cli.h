#pragma once

#include "bank/Bank.h"

#include <cstdint>
#include <iosfwd>
#include <string>
#include <string_view>

namespace bank::cli {

// Interactive menu-driven front end for a Bank.
//
// All input is read a whole line at a time and parsed explicitly, so a bad
// entry (letters where a number belongs, a name with spaces, an empty line)
// only re-prompts that one field. The original version mixed `cin >> x` with
// getline(); one unexpected token left cin in a failed state and the program
// either quit silently or looped forever.
//
// Streams are injected rather than hard-coded to std::cin / std::cout, which
// lets the test suite drive full sessions with scripted input.
class Cli {
public:
    Cli(Bank& bank, std::istream& in, std::ostream& out);

    // Runs the menu loop until the user quits or input ends. Returns an exit code.
    int run();

private:
    // Commands
    void createAccount();
    void deposit();
    void withdraw();
    void display();
    void removeOwner();
    void addOwner();
    void closeAccount();

    // Input helpers. Each re-prompts until it gets valid input, and throws
    // InputClosed if the input stream ends (e.g. Ctrl-D or end of a pipe).
    std::string readLine(std::string_view prompt);
    std::int64_t readInteger(std::string_view prompt, std::int64_t min, std::int64_t max);
    Money readAmount(std::string_view prompt);
    Person readPerson(std::string_view label);
    bool readYesNo(std::string_view prompt);

    // Reads an account number and looks it up; prints an error and returns
    // nullptr if it does not exist.
    const Account* readExistingAccount();

    void printMenu();
    void report(Status status);

    Bank& bank_;
    std::istream& in_;
    std::ostream& out_;
};

} // namespace bank::cli
