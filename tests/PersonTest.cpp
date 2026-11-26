#include "bank/Person.h"

#include <gtest/gtest.h>

#include <string>

using bank::Date;
using bank::Person;
using bank::Status;

namespace {
const Date kToday{2026, 11, 25};
}

TEST(DateParse, AcceptsSeveralSeparators) {
    EXPECT_EQ(Date::parse("04/15/2001"), (Date{2001, 4, 15}));
    EXPECT_EQ(Date::parse("4-15-2001"), (Date{2001, 4, 15}));
    EXPECT_EQ(Date::parse("4 15 2001"), (Date{2001, 4, 15})); // the original input format
    EXPECT_EQ(Date::parse("  4/15/2001  "), (Date{2001, 4, 15}));
}

TEST(DateParse, RejectsMalformedAndImpossibleDates) {
    for (const char* bad : {"", "4/15", "4/15/2001/7", "April 15 2001", "13/01/2001",
                            "00/10/2001", "02/30/2001", "02/29/2001", "02/29/1900", "4/15/2001x"}) {
        EXPECT_FALSE(Date::parse(bad).has_value()) << "should reject: \"" << bad << '"';
    }
}

TEST(DateParse, HandlesLeapYears) {
    EXPECT_TRUE(Date::parse("02/29/2000").has_value()); // divisible by 400
    EXPECT_TRUE(Date::parse("02/29/2024").has_value());
}

TEST(Date, FormatsAsMmDdYyyy) { EXPECT_EQ((Date{2001, 4, 5}).toString(), "04/05/2001"); }

TEST(Person, MakePersonNormalizesWhitespace) {
    const Person p = bank::makePerson("  Joyce   Smith ", {2001, 4, 15}, " 123  Main St ");
    EXPECT_EQ(p.name, "Joyce Smith");
    EXPECT_EQ(p.address, "123 Main St");
    EXPECT_EQ(p, bank::makePerson("Joyce Smith", {2001, 4, 15}, "123 Main St"));
}

TEST(PersonValidate, AcceptsValidOwner) {
    EXPECT_EQ(bank::validate(bank::makePerson("Joyce Smith", {2001, 4, 15}, "1 Main St"), kToday),
              Status::Ok);
}

TEST(PersonValidate, RejectsBadFields) {
    EXPECT_EQ(bank::validate(bank::makePerson("   ", {2001, 4, 15}, "1 Main St"), kToday),
              Status::InvalidName);
    EXPECT_EQ(bank::validate(bank::makePerson(std::string(101, 'a'), {2001, 4, 15}, "x"), kToday),
              Status::InvalidName);
    EXPECT_EQ(bank::validate(bank::makePerson("A", {2001, 4, 15}, ""), kToday),
              Status::InvalidAddress);
    EXPECT_EQ(bank::validate(bank::makePerson("A", {1899, 12, 31}, "x"), kToday),
              Status::InvalidDateOfBirth);
    EXPECT_EQ(bank::validate(bank::makePerson("A", {2026, 11, 26}, "x"), kToday),
              Status::InvalidDateOfBirth); // tomorrow
    EXPECT_EQ(bank::validate(bank::makePerson("A", {2026, 11, 25}, "x"), kToday), Status::Ok);
}
