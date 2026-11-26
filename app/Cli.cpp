#include "Cli.h"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <istream>
#include <limits>
#include <ostream>
#include <vector>

namespace bank::cli {

namespace {

// Thrown when the input stream ends, so every prompt can bail out cleanly.
struct InputClosed {};

std::string_view trim(std::string_view s) {
    const auto isSpace = [](char c) { return std::isspace(static_cast<unsigned char>(c)) != 0; };
    while (!s.empty() && isSpace(s.front())) s.remove_prefix(1);
    while (!s.empty() && isSpace(s.back())) s.remove_suffix(1);
    return s;
}

std::string toLower(std::string_view s) {
    std::string out{s};
    std::transform(out.begin(), out.end(), out.begin(),
                   [](char c) { return static_cast<char>(std::tolower(static_cast<unsigned char>(c))); });
    return out;
}

enum MenuChoice : std::int64_t {
    kCreate = 1, kDeposit, kWithdraw, kDisplay, kRemoveOwner, kAddOwner, kCloseAccount, kQuit
};

constexpr std::int64_t kMaxAccountId = std::numeric_limits<std::int64_t>::max();

} // namespace

Cli::Cli(Bank& bank, std::istream& in, std::ostream& out) : bank_{bank}, in_{in}, out_{out} {}

int Cli::run() {
    try {
        while (true) {
            printMenu();
            switch (readInteger("Choice: ", kCreate, kQuit)) {
                case kCreate:       createAccount(); break;
                case kDeposit:      deposit(); break;
                case kWithdraw:     withdraw(); break;
                case kDisplay:      display(); break;
                case kRemoveOwner:  removeOwner(); break;
                case kAddOwner:     addOwner(); break;
                case kCloseAccount: closeAccount(); break;
                case kQuit:
                    out_ << "Goodbye!\n";
                    return 0;
                default: break; // unreachable: readInteger enforces the range
            }
            out_ << '\n';
        }
    } catch (const InputClosed&) {
        out_ << "\nInput closed. Exiting.\n";
        return 0;
    }
}

void Cli::printMenu() {
    out_ << "Menu\n"
            "----\n"
            "1->Create account 2->Deposit   3->Withdraw     4->Display\n"
            "5->Delete owner   6->Add owner 7->Delete accnt 8->Quit\n";
}

void Cli::report(Status status) { out_ << describe(status) << '\n'; }

// ---------------------------------------------------------------------------
// Commands
// ---------------------------------------------------------------------------

void Cli::createAccount() {
    const auto ownerCount = static_cast<std::size_t>(
        readInteger("Enter number of owners: ", 1, static_cast<std::int64_t>(Account::kMaxOwners)));

    std::vector<Person> owners;
    owners.reserve(ownerCount);
    while (owners.size() < ownerCount) {
        Person owner = readPerson("Owner " + std::to_string(owners.size() + 1));
        if (std::find(owners.begin(), owners.end(), owner) != owners.end()) {
            report(Status::DuplicateOwner);
            continue;
        }
        owners.push_back(std::move(owner));
    }

    while (true) {
        const Money opening = readAmount("Enter opening deposit (0 or more): ");
        const Result<AccountId> result = bank_.openAccount(owners, opening);
        if (result) {
            out_ << "Account #" << result.value() << " created with a balance of "
                 << opening.toString() << '\n';
            return;
        }
        report(result.status());
        if (result.status() != Status::BalanceLimitExceeded) return;
    }
}

void Cli::deposit() {
    const Account* account = readExistingAccount();
    if (!account) return;
    const AccountId id = account->id();
    const Money amount = readAmount("Enter amount: ");
    if (const Status s = bank_.deposit(id, amount); s != Status::Ok) return report(s);
    out_ << "Deposited " << amount.toString() << ". New balance is "
         << bank_.find(id)->balance().toString() << '\n';
}

void Cli::withdraw() {
    const Account* account = readExistingAccount();
    if (!account) return;
    const AccountId id = account->id();
    const Money amount = readAmount("Enter amount: ");
    if (const Status s = bank_.withdraw(id, amount); s != Status::Ok) {
        report(s);
        if (s == Status::InsufficientFunds) {
            out_ << "Available balance is " << bank_.find(id)->balance().toString() << '\n';
        }
        return;
    }
    out_ << "Withdrew " << amount.toString() << ". New balance is "
         << bank_.find(id)->balance().toString() << '\n';
}

void Cli::display() {
    if (bank_.size() == 0) {
        out_ << "No accounts on file.\n";
        return;
    }
    for (const auto& [id, account] : bank_.accounts()) {
        out_ << "Account #" << id << '\n' << "--------------\n";
        int n = 1;
        for (const Person& owner : account.owners()) {
            out_ << "  Owner " << n++ << ": " << owner.name << " (DOB "
                 << owner.dateOfBirth.toString() << ")\n"
                 << "           " << owner.address << '\n';
        }
        out_ << "  Balance: " << account.balance().toString() << "\n\n";
    }
}

void Cli::removeOwner() {
    const Account* account = readExistingAccount();
    if (!account) return;
    const AccountId id = account->id();
    const std::vector<Person>& owners = account->owners();
    if (owners.size() == 1) return report(Status::LastOwner);

    // Pick from a numbered list instead of retyping the owner's details exactly.
    for (std::size_t i = 0; i < owners.size(); ++i) {
        out_ << "  " << (i + 1) << ") " << owners[i].name << " (DOB "
             << owners[i].dateOfBirth.toString() << ")\n";
    }
    const auto choice = readInteger("Owner to remove (0 to cancel): ", 0,
                                    static_cast<std::int64_t>(owners.size()));
    if (choice == 0) {
        out_ << "Cancelled.\n";
        return;
    }

    // Copy before removing: the reference into the vector dies on erase.
    const Person target = owners[static_cast<std::size_t>(choice - 1)];
    if (const Status s = bank_.removeOwner(id, target); s != Status::Ok) return report(s);
    out_ << target.name << " removed from account #" << id << '\n';
}

void Cli::addOwner() {
    const Account* account = readExistingAccount();
    if (!account) return;
    const AccountId id = account->id();
    if (account->owners().size() >= Account::kMaxOwners) return report(Status::TooManyOwners);

    const Person owner = readPerson("New owner");
    if (const Status s = bank_.addOwner(id, owner); s != Status::Ok) return report(s);
    out_ << owner.name << " added to account #" << id << '\n';
}

void Cli::closeAccount() {
    const Account* account = readExistingAccount();
    if (!account) return;
    const AccountId id = account->id();
    if (!account->balance().isZero()) {
        report(Status::AccountNotEmpty);
        out_ << "Current balance is " << account->balance().toString() << '\n';
        return;
    }
    if (!readYesNo("Close account #" + std::to_string(id) + "? (y/n): ")) {
        out_ << "Cancelled.\n";
        return;
    }
    if (const Status s = bank_.closeAccount(id); s != Status::Ok) return report(s);
    out_ << "Account #" << id << " closed\n";
}

// ---------------------------------------------------------------------------
// Input helpers
// ---------------------------------------------------------------------------

std::string Cli::readLine(std::string_view prompt) {
    out_ << prompt << std::flush;
    std::string line;
    if (!std::getline(in_, line)) throw InputClosed{};
    if (!line.empty() && line.back() == '\r') line.pop_back(); // Windows line endings
    return line;
}

std::int64_t Cli::readInteger(std::string_view prompt, std::int64_t min, std::int64_t max) {
    while (true) {
        const std::string line = readLine(prompt);
        const std::string_view text = trim(line);
        std::int64_t value = 0;
        const auto [end, ec] = std::from_chars(text.data(), text.data() + text.size(), value);
        if (!text.empty() && ec == std::errc{} && end == text.data() + text.size() &&
            value >= min && value <= max) {
            return value;
        }
        out_ << "Please enter a whole number from " << min << " to " << max << ".\n";
    }
}

Money Cli::readAmount(std::string_view prompt) {
    while (true) {
        if (const auto amount = Money::parse(readLine(prompt))) return *amount;
        out_ << "Please enter a dollar amount such as 25 or 25.50 (no minus sign).\n";
    }
}

Person Cli::readPerson(std::string_view label) {
    std::string name;
    while (true) {
        name = readLine(std::string{label} + " name: ");
        name = makePerson(name, {}, "").name; // normalize whitespace
        if (const Status s = validateName(name); s == Status::Ok) break;
        else report(s);
    }

    Date dob;
    while (true) {
        const auto parsed = Date::parse(readLine(std::string{label} + " date of birth (MM/DD/YYYY): "));
        if (!parsed) {
            out_ << "Please enter a real date as MM/DD/YYYY, e.g. 04/15/2001.\n";
            continue;
        }
        if (const Status s = validateDateOfBirth(*parsed); s != Status::Ok) {
            report(s);
            continue;
        }
        dob = *parsed;
        break;
    }

    while (true) {
        const Person person = makePerson(name, dob, readLine(std::string{label} + " address: "));
        if (const Status s = validateAddress(person.address); s == Status::Ok) return person;
        else report(s);
    }
}

bool Cli::readYesNo(std::string_view prompt) {
    while (true) {
        const std::string answer = toLower(trim(readLine(prompt)));
        if (answer == "y" || answer == "yes") return true;
        if (answer == "n" || answer == "no") return false;
        out_ << "Please answer y or n.\n";
    }
}

const Account* Cli::readExistingAccount() {
    const AccountId id = readInteger("Enter account number: ", 0, kMaxAccountId);
    const Account* account = bank_.find(id);
    if (!account) report(Status::AccountNotFound);
    return account;
}

} // namespace bank::cli
