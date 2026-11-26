cmake_minimum_required(VERSION 3.20)
project(bank_ledger VERSION 2.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(BANK_BUILD_TESTS "Build the unit test suite" ON)
option(BANK_SANITIZE "Build with AddressSanitizer + UndefinedBehaviorSanitizer" OFF)

# ---------------------------------------------------------------------------
# Shared compiler settings
# ---------------------------------------------------------------------------
add_library(bank_warnings INTERFACE)
if(MSVC)
    target_compile_options(bank_warnings INTERFACE /W4 /permissive-)
else()
    target_compile_options(bank_warnings INTERFACE
        -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion)
endif()

if(BANK_SANITIZE AND NOT MSVC)
    add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address,undefined)
endif()

# ---------------------------------------------------------------------------
# Core library: domain logic only, no I/O. Reused by the CLI and (later) the
# REST API, so all business rules live in exactly one place.
# ---------------------------------------------------------------------------
add_library(bank_core
    src/Money.cpp
    src/Person.cpp
    src/Status.cpp
    src/Account.cpp
    src/Bank.cpp
)
target_include_directories(bank_core PUBLIC include)
target_link_libraries(bank_core PRIVATE bank_warnings)

# ---------------------------------------------------------------------------
# Interactive command-line front end
# ---------------------------------------------------------------------------
add_library(bank_cli app/Cli.cpp)
target_include_directories(bank_cli PUBLIC app)
target_link_libraries(bank_cli PUBLIC bank_core PRIVATE bank_warnings)

add_executable(bank app/main.cpp)
target_link_libraries(bank PRIVATE bank_cli bank_warnings)

# ---------------------------------------------------------------------------
# Tests (GoogleTest is downloaded automatically on first configure)
# ---------------------------------------------------------------------------
if(BANK_BUILD_TESTS)
    find_package(GTest 1.11 CONFIG QUIET) # use an installed copy if there is one
    if(NOT GTest_FOUND)
        include(FetchContent)
        FetchContent_Declare(
            googletest
            GIT_REPOSITORY https://github.com/google/googletest.git
            GIT_TAG        v1.15.2
            GIT_SHALLOW    TRUE
        )
        set(gtest_force_shared_crt ON CACHE BOOL "" FORCE) # Windows: match CRT
        set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
        FetchContent_MakeAvailable(googletest)
    endif()

    enable_testing()
    add_executable(bank_tests
        tests/MoneyTest.cpp
        tests/PersonTest.cpp
        tests/AccountTest.cpp
        tests/BankTest.cpp
        tests/CliTest.cpp
    )
    target_link_libraries(bank_tests PRIVATE bank_cli GTest::gtest_main bank_warnings)

    include(GoogleTest)
    gtest_discover_tests(bank_tests PROPERTIES TIMEOUT 10)
endif()
