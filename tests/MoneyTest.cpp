#include "bank/Money.h"

#include <gtest/gtest.h>

#include <limits>

using bank::Money;

TEST(MoneyParse, AcceptsCommonFormats) {
    EXPECT_EQ(Money::parse("12")->cents(), 1200);
    EXPECT_EQ(Money::parse("12.5")->cents(), 1250);
    EXPECT_EQ(Money::parse("12.50")->cents(), 1250);
    EXPECT_EQ(Money::parse("0.01")->cents(), 1);
    EXPECT_EQ(Money::parse(".99")->cents(), 99);
    EXPECT_EQ(Money::parse("$1250.00")->cents(), 125000);
    EXPECT_EQ(Money::parse("  42  ")->cents(), 4200);
    EXPECT_EQ(Money::parse("0")->cents(), 0);
}

TEST(MoneyParse, RejectsInvalidInput) {
    for (const char* bad : {"", " ", "$", ".", "12.", "-5", "+5", "abc", "12abc", "1.234",
                            "1e5", "1,000", "12.3.4", "0x10", "nan", "inf"}) {
        EXPECT_FALSE(Money::parse(bad).has_value()) << "should reject: \"" << bad << '"';
    }
}

TEST(MoneyParse, RejectsValuesTooLargeToStore) {
    EXPECT_TRUE(Money::parse("9999999999999.99").has_value());
    EXPECT_FALSE(Money::parse("99999999999999").has_value());
    EXPECT_FALSE(Money::parse("99999999999999999999999999").has_value()); // would overflow int64
}

// Regression: with double, 0.10 + 0.20 - 0.30 left 0.00000000000000006 behind,
// a balance that displayed as "$0.00" but was not zero.
TEST(MoneyArithmetic, IsExactUnlikeFloatingPoint) {
    const Money sum = *Money::parse("0.10") + *Money::parse("0.20");
    EXPECT_EQ(sum, *Money::parse("0.30"));
    EXPECT_TRUE((sum - *Money::parse("0.30")).isZero());

    Money total;
    for (int i = 0; i < 1000; ++i) total = total + Money::fromCents(1);
    EXPECT_EQ(total, *Money::parse("10.00"));
}

TEST(MoneyFormat, UsesDollarsCentsAndThousandsSeparators) {
    EXPECT_EQ(Money::fromCents(0).toString(), "$0.00");
    EXPECT_EQ(Money::fromCents(5).toString(), "$0.05");
    EXPECT_EQ(Money::fromCents(123456).toString(), "$1,234.56");
    EXPECT_EQ(Money::fromCents(100000000).toString(), "$1,000,000.00");
    EXPECT_EQ(Money::fromCents(-250).toString(), "-$2.50");
    EXPECT_EQ(Money::fromCents(std::numeric_limits<Money::Cents>::min()).toString(),
              "-$92,233,720,368,547,758.08");
}
