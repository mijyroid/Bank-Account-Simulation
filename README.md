# Bank Account Management System

A C++20 banking system with multi-owner accounts, exact money arithmetic, and strict input validation, built around a reusable core library with a full unit and end-to-end test suite.

The project started as a single-file class assignment and is being rebuilt step by step into a small core-banking ledger with a REST API and web dashboard (see [Roadmap](#roadmap)).

## Features

- Open accounts with up to 10 joint owners (no limit on the number of accounts)
- Deposits and withdrawals with overdraft and balance-limit protection
- Add owners and remove them from a numbered list; an account always keeps at least one owner
- Close accounts. Closing is refused while money remains, so funds can never silently disappear
- Account numbers start at 1000 and are never reused
- Input validation on every field: real calendar dates (leap years included), no future birth dates, no negative or sub-cent amounts. Bad input re-prompts that field instead of crashing or quitting

## Architecture

```
┌──────────────────────┐     ┌───────────────────────┐
│  app/  (bank_cli)    │     │  REST API (planned)   │
│  Cli: menu + input   │     │  HTTP + JSON          │
└──────────┬───────────┘     └───────────┬───────────┘
           │   both front ends call the same core   │
           ▼                                         ▼
┌─────────────────────────────────────────────────────┐
│  include/bank, src/  (bank_core): no I/O at all     │
│  Bank ─ owns ─► Account ─ has ─► Person, Date       │
│  Money (integer cents) · Status / Result<T>         │
└─────────────────────────────────────────────────────┘
```

| Path | Purpose |
|---|---|
| `include/bank/Money.h` | Exact currency type stored as `int64_t` cents; parsing and `$1,234.56` formatting |
| `include/bank/Person.h` | `Date` (validated with `std::chrono`) and `Person`, plus field validators |
| `include/bank/Status.h` | `enum class Status` for every outcome, and a small `Result<T>` |
| `include/bank/Account.h` | One account; enforces its invariants |
| `include/bank/Bank.h` | All accounts; the single entry point front ends use |
| `app/Cli.{h,cpp}` | Interactive menu that reads from any `std::istream`, so it can be tested |
| `tests/` | GoogleTest suite: unit tests for the core plus scripted end-to-end CLI sessions |

## Building and running

Requires CMake 3.20+ and a C++20 compiler (GCC 11+, Clang 14+, MSVC 2022, or Apple Clang 15+). GoogleTest is downloaded automatically the first time you configure.

```bash
cmake -S . -B build
cmake --build build
./build/bank                     # Windows: build\Debug\bank.exe
```

Run the tests:

```bash
ctest --test-dir build --output-on-failure
```

Run the tests under AddressSanitizer and UndefinedBehaviorSanitizer (GCC or Clang):

```bash
cmake -S . -B build-asan -DBANK_SANITIZE=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build-asan && ctest --test-dir build-asan
```

## Example session

```
Menu
----
1->Create account 2->Deposit   3->Withdraw     4->Display
5->Delete owner   6->Add owner 7->Delete accnt 8->Quit
Choice: 1
Enter number of owners: 1
Owner 1 name: Joyce Smith
Owner 1 date of birth (MM/DD/YYYY): 02/30/2001
Please enter a real date as MM/DD/YYYY, e.g. 04/15/2001.
Owner 1 date of birth (MM/DD/YYYY): 04/15/2001
Owner 1 address: 123 Main St, Dallas TX
Enter opening deposit (0 or more): 250
Account #1000 created with a balance of $250.00

Choice: 3
Enter account number: 1000
Enter amount: 300
Insufficient funds
Available balance is $250.00
```

## Design decisions

**Money is stored as integer cents, not `double`.** Binary floating point can't represent most decimal fractions exactly. In the original version, depositing $0.10 and $0.20 and then withdrawing $0.30 left a hidden balance of 0.00000000000000006 that displayed as "$0.00". `Money` wraps an `int64_t` count of cents and parses user input digit by digit, so floating point is never involved. Balances are capped at $1 trillion, which makes overflow impossible.

**Rule of Zero instead of manual memory management.** The original `Account` owned a raw `Person*` array but had no copy constructor or copy assignment, so copying an account caused a double `delete[]`. Owners now live in a `std::vector`, so copying, moving and destruction are correct automatically. A regression test checks this under AddressSanitizer.

**Errors are values (`Status`, `Result<T>`), not magic numbers.** The old functions returned `0`/`1`/`2`, and the meaning changed from function to function. Every outcome is now a named `enum class` value with one human-readable description, and results are `[[nodiscard]]` so the compiler flags any ignored error.

**Business rules live only in the core.** The CLI never changes an account directly; it calls `Bank`, which validates everything. That means the upcoming REST API gets exactly the same rules for free and can't bypass them.

**Line-based input.** The original mixed `cin >> x` with `getline`. One stray token, such as a two-word name in "Add owner", left `cin` in a failed state and the menu looped forever. The CLI now reads whole lines and parses them explicitly, re-prompts on bad input, handles Windows `\r\n` line endings, and exits cleanly at end of input.

## Testing

47 tests in 5 suites, all passing with zero compiler warnings (`-Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion`) on GCC and Clang, and clean under ASan + UBSan. Each bug found in the original program has a named `CliRegression` or regression test that reproduces it.

## Roadmap

- [x] **Step 1: Foundation.** Modern C++20 rewrite, exact money, input validation, CMake, test suite
- [ ] **Step 2: Ledger and persistence.** Transfers, append-only double-entry transaction history, SQLite storage with atomic transactions
- [ ] **Step 3: Security and audit.** Tamper-evident SHA-256 hash-chained audit log, hashed PINs and role-based access, pluggable fraud-detection rules
- [ ] **Step 4: Concurrency.** Thread-safe transfers with deadlock-free lock ordering, plus a stress test proving money is conserved
- [ ] **Step 5: CI.** GitHub Actions running the tests under sanitizers on every push
- [ ] **Step 6: REST API and dashboard.** HTTP/JSON API over the same core, with a web dashboard
