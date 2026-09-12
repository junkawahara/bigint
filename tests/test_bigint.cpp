#include <bigint/bigint.hpp>
#include <gtest/gtest.h>

#include <algorithm>
#include <climits>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <random>
#include <set>
#include <sstream>
#include <string>
#include <type_traits>
#include <unordered_set>
#include <utility>

using bigint::BigInt;

// =============================================================
// Phase 1: Core foundation tests
// =============================================================

TEST(BigIntConstruct, DefaultIsZero) {
    BigInt a;
    EXPECT_TRUE(a.is_zero());
    EXPECT_EQ(a.sign(), 0);
    EXPECT_FALSE(static_cast<bool>(a));
}

TEST(BigIntConstruct, FromInt) {
    BigInt a(42);
    EXPECT_FALSE(a.is_zero());
    EXPECT_EQ(a.sign(), 1);
    EXPECT_EQ(a.to_string(), "42");

    BigInt b(-42);
    EXPECT_EQ(b.sign(), -1);
    EXPECT_EQ(b.to_string(), "-42");

    BigInt c(0);
    EXPECT_TRUE(c.is_zero());
    EXPECT_EQ(c.to_string(), "0");

    int min_value = std::numeric_limits<int>::min();
    BigInt d(min_value);
    EXPECT_EQ(d.sign(), -1);
    EXPECT_EQ(d.to_string(), std::to_string(min_value));

    int max_value = std::numeric_limits<int>::max();
    BigInt e(max_value);
    EXPECT_EQ(e.to_string(), std::to_string(max_value));
}

TEST(BigIntConstruct, FromUnsignedInt) {
    BigInt a(42u);
    EXPECT_EQ(a.sign(), 1);
    EXPECT_EQ(a.to_string(), "42");

    BigInt b(0u);
    EXPECT_TRUE(b.is_zero());

    // Max unsigned int
    unsigned int max_value = std::numeric_limits<unsigned int>::max();
    BigInt c(max_value);
    EXPECT_EQ(c.sign(), 1);
    EXPECT_EQ(c.to_string(), std::to_string(max_value));
}

TEST(BigIntConstruct, FromLong) {
    long positive = 123456789L;
    BigInt a(positive);
    EXPECT_EQ(a.to_string(), std::to_string(positive));

    BigInt b(static_cast<long>(0));
    EXPECT_TRUE(b.is_zero());

    long min_value = std::numeric_limits<long>::min();
    BigInt c(min_value);
    EXPECT_EQ(c.to_string(), std::to_string(min_value));

    long max_value = std::numeric_limits<long>::max();
    BigInt d(max_value);
    EXPECT_EQ(d.to_string(), std::to_string(max_value));
}

TEST(BigIntConstruct, FromUnsignedLong) {
    unsigned long positive = 123456789UL;
    BigInt a(positive);
    EXPECT_EQ(a.to_string(), std::to_string(positive));

    BigInt b(static_cast<unsigned long>(0));
    EXPECT_TRUE(b.is_zero());

    unsigned long max_value = std::numeric_limits<unsigned long>::max();
    BigInt c(max_value);
    EXPECT_EQ(c.to_string(), std::to_string(max_value));
}

TEST(BigIntConstruct, FromLongLong) {
    BigInt a(1234567890123LL);
    EXPECT_EQ(a.sign(), 1);
    EXPECT_EQ(a.to_string(), "1234567890123");

    BigInt b(-1234567890123LL);
    EXPECT_EQ(b.sign(), -1);
    EXPECT_EQ(b.to_string(), "-1234567890123");

    BigInt c(0LL);
    EXPECT_TRUE(c.is_zero());

    // LLONG_MIN edge case
    long long min_value = std::numeric_limits<long long>::min();
    BigInt d(min_value);
    EXPECT_EQ(d.sign(), -1);
    EXPECT_EQ(d.to_string(), std::to_string(min_value));

    // LLONG_MAX
    long long max_value = std::numeric_limits<long long>::max();
    BigInt e(max_value);
    EXPECT_EQ(e.sign(), 1);
    EXPECT_EQ(e.to_string(), std::to_string(max_value));

    // Values straddling the 32-bit limb boundary
    EXPECT_EQ(BigInt(4294967296LL).to_hex_upper(), "100000000");
    EXPECT_EQ(BigInt(-4294967296LL).to_hex_upper(), "-100000000");
}

TEST(BigIntConstruct, FromUnsignedLongLong) {
    BigInt a(1234567890123ULL);
    EXPECT_EQ(a.sign(), 1);
    EXPECT_EQ(a.to_string(), "1234567890123");

    BigInt b(0ULL);
    EXPECT_TRUE(b.is_zero());
    EXPECT_EQ(b.to_string(), "0");

    // Limb boundary: 2^32-1 fits in one limb, 2^32 needs two
    EXPECT_EQ(BigInt(4294967295ULL).to_string(), "4294967295");
    EXPECT_EQ(BigInt(4294967295ULL).to_hex_upper(), "FFFFFFFF");
    EXPECT_EQ(BigInt(4294967296ULL).to_string(), "4294967296");
    EXPECT_EQ(BigInt(4294967296ULL).to_hex_upper(), "100000000");

    // ULLONG_MAX: the top bit must survive
    unsigned long long max_value =
        std::numeric_limits<unsigned long long>::max();
    BigInt c(max_value);
    EXPECT_EQ(c.sign(), 1);
    EXPECT_EQ(c.to_string(), std::to_string(max_value));
}

TEST(BigIntConstruct, CopyAndMove) {
    BigInt a(42);
    BigInt b(a);  // copy
    EXPECT_EQ(a, b);

    BigInt c(std::move(b));  // move
    EXPECT_EQ(c, BigInt(42));
    b = BigInt(-7);
    EXPECT_EQ(b, BigInt(-7));
}

TEST(BigIntConstruct, CopyAssign) {
    BigInt a(42);
    BigInt b;
    b = a;
    EXPECT_EQ(a, b);
}

TEST(BigIntConstruct, MoveAssign) {
    BigInt a(42);
    BigInt b;
    b = std::move(a);
    EXPECT_EQ(b, BigInt(42));
    a = BigInt(-7);
    EXPECT_EQ(a, BigInt(-7));
}

TEST(BigIntConstruct, SelfMoveAssignKeepsValue) {
    BigInt a(-42);
    BigInt& same = a;
    a = std::move(same);
    EXPECT_EQ(a, BigInt(-42));
}

TEST(BigIntUtility, Swap) {
    BigInt a(42);
    BigInt b(-99);
    a.swap(b);
    EXPECT_EQ(a, BigInt(-99));
    EXPECT_EQ(b, BigInt(42));
}

TEST(BigIntUtility, FreeSwap) {
    BigInt a(42);
    BigInt b(-99);
    swap(a, b);
    EXPECT_EQ(a, BigInt(-99));
    EXPECT_EQ(b, BigInt(42));
}

TEST(BigIntUtility, OperatorBool) {
    EXPECT_FALSE(static_cast<bool>(BigInt(0)));
    EXPECT_TRUE(static_cast<bool>(BigInt(1)));
    EXPECT_TRUE(static_cast<bool>(BigInt(-1)));
}

TEST(BigIntCompare, Equality) {
    EXPECT_EQ(BigInt(0), BigInt(0));
    EXPECT_EQ(BigInt(42), BigInt(42));
    EXPECT_EQ(BigInt(-42), BigInt(-42));
    EXPECT_NE(BigInt(42), BigInt(-42));
    EXPECT_NE(BigInt(42), BigInt(43));
}

// =============================================================
// Phase 2: Comparison and addition/subtraction
// =============================================================

TEST(BigIntCompare, LessThan) {
    EXPECT_LT(BigInt(0), BigInt(1));
    EXPECT_LT(BigInt(-1), BigInt(0));
    EXPECT_LT(BigInt(-2), BigInt(-1));
    EXPECT_LT(BigInt(1), BigInt(2));
    EXPECT_FALSE(BigInt(1) < BigInt(1));
    EXPECT_FALSE(BigInt(1) < BigInt(0));
}

TEST(BigIntCompare, GreaterThan) {
    EXPECT_GT(BigInt(1), BigInt(0));
    EXPECT_GT(BigInt(0), BigInt(-1));
    EXPECT_GT(BigInt(-1), BigInt(-2));
    EXPECT_GT(BigInt(2), BigInt(1));
}

TEST(BigIntCompare, LessEqual) {
    EXPECT_LE(BigInt(0), BigInt(0));
    EXPECT_LE(BigInt(0), BigInt(1));
    EXPECT_LE(BigInt(-1), BigInt(-1));
}

TEST(BigIntCompare, GreaterEqual) {
    EXPECT_GE(BigInt(0), BigInt(0));
    EXPECT_GE(BigInt(1), BigInt(0));
    EXPECT_GE(BigInt(-1), BigInt(-1));
}

TEST(BigIntCompare, LargeNumbers) {
    BigInt a(LLONG_MAX);
    BigInt b(LLONG_MAX);
    EXPECT_EQ(a, b);
    EXPECT_LE(a, b);
    EXPECT_GE(a, b);

    BigInt c(LLONG_MIN);
    EXPECT_LT(c, a);
    EXPECT_GT(a, c);
}

TEST(BigIntArith, UnaryMinus) {
    EXPECT_EQ(-BigInt(42), BigInt(-42));
    EXPECT_EQ(-BigInt(-42), BigInt(42));
    EXPECT_EQ(-BigInt(0), BigInt(0));
}

TEST(BigIntArith, UnaryPlus) {
    BigInt a(42);
    EXPECT_EQ(+a, a);
}

TEST(BigIntArith, AddPositive) {
    EXPECT_EQ(BigInt(3) + BigInt(4), BigInt(7));
    EXPECT_EQ(BigInt(0) + BigInt(0), BigInt(0));
    EXPECT_EQ(BigInt(0) + BigInt(5), BigInt(5));
}

TEST(BigIntArith, AddNegative) {
    EXPECT_EQ(BigInt(-3) + BigInt(-4), BigInt(-7));
    EXPECT_EQ(BigInt(-3) + BigInt(4), BigInt(1));
    EXPECT_EQ(BigInt(3) + BigInt(-4), BigInt(-1));
}

TEST(BigIntArith, AddCarry) {
    // Test carry across limbs
    BigInt a(0xFFFFFFFFU);
    BigInt b(1);
    BigInt sum = a + b;
    EXPECT_EQ(sum, BigInt(0x100000000LL));
}

TEST(BigIntArith, SubBasic) {
    EXPECT_EQ(BigInt(7) - BigInt(4), BigInt(3));
    EXPECT_EQ(BigInt(4) - BigInt(7), BigInt(-3));
    EXPECT_EQ(BigInt(4) - BigInt(4), BigInt(0));
}

TEST(BigIntArith, SubNegative) {
    EXPECT_EQ(BigInt(-3) - BigInt(-4), BigInt(1));
    EXPECT_EQ(BigInt(-4) - BigInt(-3), BigInt(-1));
    EXPECT_EQ(BigInt(3) - BigInt(-4), BigInt(7));
    EXPECT_EQ(BigInt(-3) - BigInt(4), BigInt(-7));
}

TEST(BigIntArith, PlusEqualsSelf) {
    BigInt a(42);
    a += a;
    EXPECT_EQ(a, BigInt(84));
}

TEST(BigIntArith, MinusEqualsSelf) {
    BigInt a(42);
    a -= a;
    EXPECT_EQ(a, BigInt(0));
}

TEST(BigIntArith, Abs) {
    EXPECT_EQ(abs(BigInt(42)), BigInt(42));
    EXPECT_EQ(abs(BigInt(-42)), BigInt(42));
    EXPECT_EQ(abs(BigInt(0)), BigInt(0));
}

// =============================================================
// Phase 3: Multiplication
// =============================================================

TEST(BigIntMul, Basic) {
    EXPECT_EQ(BigInt(3) * BigInt(4), BigInt(12));
    EXPECT_EQ(BigInt(-3) * BigInt(4), BigInt(-12));
    EXPECT_EQ(BigInt(-3) * BigInt(-4), BigInt(12));
    EXPECT_EQ(BigInt(0) * BigInt(12345), BigInt(0));
    EXPECT_EQ(BigInt(12345) * BigInt(0), BigInt(0));
    EXPECT_EQ(BigInt(1) * BigInt(42), BigInt(42));
}

TEST(BigIntMul, Large) {
    // 2^32 * 2^32 = 2^64
    BigInt a(1LL << 32);
    BigInt b(1LL << 32);
    BigInt product = a * b;

    // 2^64 as BigInt
    BigInt expected(1ULL);
    expected <<= 64;
    EXPECT_EQ(product, expected);
}

TEST(BigIntMul, TimesEqualsSelf) {
    BigInt a(12345);
    a *= a;
    EXPECT_EQ(a, BigInt(12345LL * 12345LL));
}

TEST(BigIntMul, LargeProduct) {
    // 1000000000 * 1000000000 = 10^18
    BigInt a(1000000000);
    BigInt b(1000000000);
    BigInt product = a * b;
    EXPECT_EQ(product, BigInt(1000000000000000000LL));
}

// =============================================================
// Phase 4: String conversion
// =============================================================

TEST(BigIntString, FromString) {
    EXPECT_EQ(BigInt(std::string("0")), BigInt(0));
    EXPECT_EQ(BigInt(std::string("42")), BigInt(42));
    EXPECT_EQ(BigInt(std::string("-42")), BigInt(-42));
    EXPECT_EQ(BigInt(std::string("+42")), BigInt(42));
    EXPECT_EQ(BigInt(std::string("000042")), BigInt(42));
    EXPECT_EQ(BigInt(std::string("-0")), BigInt(0));
    EXPECT_EQ(BigInt(std::string("+0")), BigInt(0));
}

TEST(BigIntString, FromStringLarge) {
    BigInt a(std::string("123456789012345678901234567890"));
    EXPECT_EQ(a.to_string(), "123456789012345678901234567890");
}

TEST(BigIntString, FromStringInvalid) {
    EXPECT_THROW(BigInt(std::string("")), std::invalid_argument);
    EXPECT_THROW(BigInt(std::string("-")), std::invalid_argument);
    EXPECT_THROW(BigInt(std::string("+")), std::invalid_argument);
    EXPECT_THROW(BigInt(std::string("abc")), std::invalid_argument);
    EXPECT_THROW(BigInt(std::string("12a3")), std::invalid_argument);
}

TEST(BigIntString, FromStringRejectsAnythingButSignAndDigits) {
    // Whitespace, a second sign, separators, prefixes and exponents
    EXPECT_THROW(BigInt(std::string("  12")), std::invalid_argument);
    EXPECT_THROW(BigInt(std::string("12 ")), std::invalid_argument);
    EXPECT_THROW(BigInt(std::string("1 2")), std::invalid_argument);
    EXPECT_THROW(BigInt(std::string("+-1")), std::invalid_argument);
    EXPECT_THROW(BigInt(std::string("-+1")), std::invalid_argument);
    EXPECT_THROW(BigInt(std::string("--1")), std::invalid_argument);
    EXPECT_THROW(BigInt(std::string("1_000")), std::invalid_argument);
    EXPECT_THROW(BigInt(std::string("1,000")), std::invalid_argument);
    EXPECT_THROW(BigInt(std::string("0x10")), std::invalid_argument);
    EXPECT_THROW(BigInt(std::string("1e5")), std::invalid_argument);
    EXPECT_THROW(BigInt(std::string("1.0")), std::invalid_argument);
    // An embedded NUL is a character like any other for std::string
    EXPECT_THROW(BigInt(std::string("1\0", 2)), std::invalid_argument);
    // Only ASCII digits: a fullwidth "1" (UTF-8) and a lone high byte,
    // which is negative where char is signed
    EXPECT_THROW(BigInt(std::string("\xEF\xBC\x91")), std::invalid_argument);
    EXPECT_THROW(BigInt(std::string("1\x80")), std::invalid_argument);
}

TEST(BigIntString, ToString) {
    EXPECT_EQ(BigInt(0).to_string(), "0");
    EXPECT_EQ(BigInt(42).to_string(), "42");
    EXPECT_EQ(BigInt(-42).to_string(), "-42");
    EXPECT_EQ(BigInt(1000000000).to_string(), "1000000000");
}

TEST(BigIntString, GetStr) {
    EXPECT_EQ(BigInt(0).get_str(), "0");
    EXPECT_EQ(BigInt(-42).get_str(), "-42");
    EXPECT_EQ(BigInt(std::string("12345678901234567890")).get_str(),
              "12345678901234567890");
}

TEST(BigIntString, ToHexUpper) {
    BigInt two32(1);
    two32 <<= 32;

    EXPECT_EQ(BigInt(0).to_hex_upper(), "0");
    EXPECT_EQ(BigInt(42).to_hex_upper(), "2A");
    EXPECT_EQ(BigInt(-42).to_hex_upper(), "-2A");
    EXPECT_EQ(BigInt(0xFFFFFFFFU).to_hex_upper(), "FFFFFFFF");
    EXPECT_EQ(two32.to_hex_upper(), "100000000");
    EXPECT_EQ((two32 + BigInt(0xABCD)).to_hex_upper(), "10000ABCD");
}

TEST(BigIntString, ToStringLLONGMIN) {
    BigInt a(LLONG_MIN);
    std::string expected = std::to_string(LLONG_MIN);
    EXPECT_EQ(a.to_string(), expected);
}

TEST(BigIntString, ToStringLLONGMAX) {
    BigInt a(LLONG_MAX);
    std::string expected = std::to_string(LLONG_MAX);
    EXPECT_EQ(a.to_string(), expected);
}

TEST(BigIntString, RoundTrip) {
    std::string nums[] = {
        "0", "1", "-1", "42", "-42",
        "9999999999999999999999999999",
        "-123456789012345678901234567890",
        "100000000000000000000000000000000"
    };
    for (const auto& s : nums) {
        EXPECT_EQ(BigInt(s).to_string(), s);
    }
}

TEST(BigIntString, StreamOutput) {
    std::ostringstream oss;
    oss << BigInt(42);
    EXPECT_EQ(oss.str(), "42");

    oss.str("");
    oss << BigInt(-123);
    EXPECT_EQ(oss.str(), "-123");
}

TEST(BigIntString, StreamInput) {
    std::istringstream iss("42");
    BigInt a;
    iss >> a;
    EXPECT_EQ(a, BigInt(42));

    std::istringstream iss2("-123");
    BigInt b;
    iss2 >> b;
    EXPECT_EQ(b, BigInt(-123));
}

TEST(BigIntString, StreamInputInvalid) {
    std::istringstream iss("abc");
    BigInt a(123);
    iss >> a;
    EXPECT_TRUE(iss.fail());
    EXPECT_EQ(a, BigInt(0));

    // A token that cannot start a number is left in the stream, so another
    // parser can still look at it.
    iss.clear();
    std::string rest;
    iss >> rest;
    EXPECT_EQ(rest, "abc");
}

TEST(BigIntString, StreamInputKeepsValueWhenNothingToExtract) {
    // The built-in extractors do not touch their target when the sentry
    // fails, so an exhausted stream must not wipe the previous value.
    std::istringstream empty_input("");
    BigInt a(123);
    empty_input >> a;
    EXPECT_TRUE(empty_input.fail());
    EXPECT_EQ(a, BigInt(123));

    std::istringstream blanks("   ");
    BigInt b(-7);
    blanks >> b;
    EXPECT_TRUE(blanks.fail());
    EXPECT_EQ(b, BigInt(-7));
}

TEST(BigIntString, StreamInputStopsAtFirstNonDigit) {
    std::istringstream iss("12xyz");
    BigInt a;
    iss >> a;
    EXPECT_FALSE(iss.fail());
    EXPECT_EQ(a, BigInt(12));

    std::string rest;
    iss >> rest;
    EXPECT_EQ(rest, "xyz");
}

TEST(BigIntString, StreamInputReadsSuccessiveValues) {
    std::istringstream iss("  42,-7 ");
    BigInt a;
    BigInt b;
    iss >> a;
    EXPECT_EQ(a, BigInt(42));
    EXPECT_EQ(iss.get(), ',');
    iss >> b;
    EXPECT_EQ(b, BigInt(-7));
}

TEST(BigIntString, StreamInputSignWithoutDigitsFails) {
    std::istringstream iss("-abc");
    BigInt a(123);
    iss >> a;
    EXPECT_TRUE(iss.fail());
    EXPECT_EQ(a, BigInt(0));
}

TEST(BigIntString, StreamInputAcceptsPlusAndLeadingZeros) {
    std::istringstream iss("+007");
    BigInt a;
    iss >> a;
    EXPECT_FALSE(iss.fail());
    EXPECT_EQ(a, BigInt(7));
}

// =============================================================
// Phase 5: Bit shifts
// =============================================================

TEST(BigIntShift, LeftShift) {
    EXPECT_EQ(BigInt(1) << 0, BigInt(1));
    EXPECT_EQ(BigInt(1) << 1, BigInt(2));
    EXPECT_EQ(BigInt(1) << 32, BigInt(1LL << 32));
    EXPECT_EQ(BigInt(1) << 33, BigInt(1LL << 33));
    EXPECT_EQ(BigInt(0) << 100, BigInt(0));
}

TEST(BigIntShift, LeftShiftNegative) {
    EXPECT_EQ(BigInt(-1) << 1, BigInt(-2));
    EXPECT_EQ(BigInt(-1) << 32, BigInt(-(1LL << 32)));
}

TEST(BigIntShift, LeftShiftMultiLimbCarry) {
    BigInt two32(1);
    two32 <<= 32;

    BigInt a = two32 + BigInt(1);
    BigInt expected(1);
    expected <<= 36;
    expected += BigInt(16);
    EXPECT_EQ(a << 4, expected);

    BigInt b = two32 + BigInt(0x80000000U);
    BigInt expected_with_carry(3);
    expected_with_carry <<= 32;
    EXPECT_EQ(b << 1, expected_with_carry);
}

TEST(BigIntShift, RightShift) {
    EXPECT_EQ(BigInt(4) >> 1, BigInt(2));
    EXPECT_EQ(BigInt(4) >> 2, BigInt(1));
    EXPECT_EQ(BigInt(4) >> 3, BigInt(0));
    EXPECT_EQ(BigInt(0) >> 100, BigInt(0));
    EXPECT_EQ(BigInt(0xFF00) >> 8, BigInt(0xFF));
}

TEST(BigIntShift, RightShiftLarge) {
    BigInt a(1);
    a <<= 100;
    a >>= 50;
    BigInt expected(1);
    expected <<= 50;
    EXPECT_EQ(a, expected);
}

TEST(BigIntShift, RightShiftNegative) {
    // Arithmetic right shift: floor division
    EXPECT_EQ(BigInt(-1) >> 1, BigInt(-1));    // -1 >> 1 = -1
    EXPECT_EQ(BigInt(-2) >> 1, BigInt(-1));    // -2 >> 1 = -1
    EXPECT_EQ(BigInt(-3) >> 1, BigInt(-2));    // -3 >> 1 = -2
    EXPECT_EQ(BigInt(-4) >> 1, BigInt(-2));    // -4 >> 1 = -2
    EXPECT_EQ(BigInt(-7) >> 1, BigInt(-4));    // -7 >> 1 = -4
    EXPECT_EQ(BigInt(-8) >> 1, BigInt(-4));    // -8 >> 1 = -4
}

TEST(BigIntShift, RightShiftNegativeLarge) {
    BigInt two32(1);
    two32 <<= 32;
    BigInt two33(1);
    two33 <<= 33;

    EXPECT_EQ((-(two33 + BigInt(1))) >> 33, BigInt(-2));
    EXPECT_EQ(BigInt(-1) >> 100, BigInt(-1));
    EXPECT_EQ((-(two32 + BigInt(1))) >> 32, BigInt(-2));
    EXPECT_EQ((-two32) >> 32, BigInt(-1));
}

TEST(BigIntShift, NegativeShiftCountThrows) {
    int negative_shift = -1;
    BigInt a(1);
    BigInt b(-8);

    EXPECT_THROW(a <<= negative_shift, std::invalid_argument);
    EXPECT_THROW(b >>= negative_shift, std::invalid_argument);
    EXPECT_THROW(BigInt(1) << negative_shift, std::invalid_argument);
    EXPECT_THROW(BigInt(-8) >> negative_shift, std::invalid_argument);
}

// Unscoped enums convert to std::size_t on their own, so they would bypass
// a check that only looks at signed integral types.
enum NegativeEnumShift { negative_enum_shift = -1 };

TEST(BigIntShift, NegativeEnumShiftCountThrows) {
    BigInt a(1);
    BigInt b(-8);

    EXPECT_THROW(a <<= negative_enum_shift, std::invalid_argument);
    EXPECT_THROW(b >>= negative_enum_shift, std::invalid_argument);
    EXPECT_THROW(BigInt(1) << negative_enum_shift, std::invalid_argument);
    EXPECT_THROW(BigInt(-8) >> negative_enum_shift, std::invalid_argument);
}

enum PositiveEnumShift { positive_enum_shift = 3 };

TEST(BigIntShift, EnumShiftCountWorks) {
    EXPECT_EQ(BigInt(1) << positive_enum_shift, BigInt(8));
    EXPECT_EQ(BigInt(64) >> positive_enum_shift, BigInt(8));

    BigInt a(1);
    a <<= positive_enum_shift;
    EXPECT_EQ(a, BigInt(8));
    a >>= positive_enum_shift;
    EXPECT_EQ(a, BigInt(1));
}

TEST(BigIntShift, UnsignedShiftCountsOfEveryWidthWork) {
    unsigned int as_uint = 3u;
    unsigned long as_ulong = 3ul;
    unsigned long long as_ulonglong = 3ull;
    std::size_t as_size_t = 3;

    EXPECT_EQ(BigInt(1) << as_uint, BigInt(8));
    EXPECT_EQ(BigInt(1) << as_ulong, BigInt(8));
    EXPECT_EQ(BigInt(1) << as_ulonglong, BigInt(8));
    EXPECT_EQ(BigInt(1) << as_size_t, BigInt(8));

    EXPECT_EQ(BigInt(64) >> as_uint, BigInt(8));
    EXPECT_EQ(BigInt(64) >> as_ulong, BigInt(8));
    EXPECT_EQ(BigInt(64) >> as_ulonglong, BigInt(8));
    EXPECT_EQ(BigInt(64) >> as_size_t, BigInt(8));
}

TEST(BigIntShift, ShiftCountTooLargeForSizeTThrows) {
    // A count that std::size_t cannot hold must be rejected instead of being
    // truncated into a different (silently wrong) shift. Only reachable
    // where std::size_t is narrower than the shift count type -- on LP64
    // every unsigned long long value already fits.
    if (sizeof(std::size_t) >= sizeof(unsigned long long)) {
        GTEST_SKIP() << "std::size_t is as wide as unsigned long long here";
    }

    const unsigned long long too_large =
        static_cast<unsigned long long>(
            std::numeric_limits<std::size_t>::max()) + 1ULL;
    BigInt a(1);
    BigInt b(-8);

    EXPECT_THROW(a <<= too_large, std::out_of_range);
    EXPECT_THROW(b >>= too_large, std::out_of_range);
    EXPECT_THROW(BigInt(1) << too_large, std::out_of_range);
    EXPECT_THROW(BigInt(-8) >> too_large, std::out_of_range);
    EXPECT_EQ(a, BigInt(1));
    EXPECT_EQ(b, BigInt(-8));
}

#if defined(__SIZEOF_INT128__)
TEST(BigIntShift, ShiftCountWiderThanSizeTIsRangeChecked) {
    // On LP64 no standard integer type is wider than std::size_t, so the
    // test above is skipped there. The range check itself can still be
    // exercised through the compiler's 128-bit type, which reaches
    // check_shift_count() the same way a wider standard type would.
    __extension__ typedef unsigned __int128 Count128;
    const Count128 max = std::numeric_limits<std::size_t>::max();

    EXPECT_EQ(bigint::detail::check_shift_count(Count128(5)),
              static_cast<std::size_t>(5));
    EXPECT_EQ(bigint::detail::check_shift_count(max),
              std::numeric_limits<std::size_t>::max());
    EXPECT_THROW(bigint::detail::check_shift_count(max + 1),
                 std::out_of_range);
    EXPECT_THROW(bigint::detail::check_shift_count(Count128(1) << 100),
                 std::out_of_range);
}
#endif  // __SIZEOF_INT128__

TEST(BigIntShift, RightShiftCrossLimb) {
    BigInt a(1);
    a <<= 64;  // = 2^64
    EXPECT_EQ(a >> 32, BigInt(1LL << 32));
    EXPECT_EQ(a >> 64, BigInt(1));
    EXPECT_EQ(a >> 65, BigInt(0));
}

// Each trait reports whether the shift expression is well-formed for a
// count of type T. A deleted overload makes the expression ill-formed in
// the SFINAE context of the decltype, so the trait comes out false, and so
// does a plain "no matching operator". The static_asserts below thus pin
// down the whole acceptance policy at compile time.
template<typename T>
struct AcceptsLeftShift {
    template<typename U>
    static auto test(int) -> decltype(
        static_cast<void>(std::declval<const BigInt&>() << std::declval<U>()),
        std::true_type());
    template<typename U>
    static std::false_type test(...);
    static const bool value = decltype(test<T>(0))::value;
};

template<typename T>
struct AcceptsRightShift {
    template<typename U>
    static auto test(int) -> decltype(
        static_cast<void>(std::declval<const BigInt&>() >> std::declval<U>()),
        std::true_type());
    template<typename U>
    static std::false_type test(...);
    static const bool value = decltype(test<T>(0))::value;
};

template<typename T>
struct AcceptsLeftShiftAssign {
    template<typename U>
    static auto test(int) -> decltype(
        static_cast<void>(std::declval<BigInt&>() <<= std::declval<U>()),
        std::true_type());
    template<typename U>
    static std::false_type test(...);
    static const bool value = decltype(test<T>(0))::value;
};

template<typename T>
struct AcceptsRightShiftAssign {
    template<typename U>
    static auto test(int) -> decltype(
        static_cast<void>(std::declval<BigInt&>() >>= std::declval<U>()),
        std::true_type());
    template<typename U>
    static std::false_type test(...);
    static const bool value = decltype(test<T>(0))::value;
};

// All four shift operators must agree on a given count type.
template<typename T>
struct ShiftCountType {
    static const bool accepted =
        AcceptsLeftShift<T>::value && AcceptsRightShift<T>::value &&
        AcceptsLeftShiftAssign<T>::value && AcceptsRightShiftAssign<T>::value;
    static const bool rejected =
        !AcceptsLeftShift<T>::value && !AcceptsRightShift<T>::value &&
        !AcceptsLeftShiftAssign<T>::value && !AcceptsRightShiftAssign<T>::value;
};

enum class ScopedShiftCount { one = 1 };

TEST(BigIntShift, CountTypesAreCheckedAtCompileTime) {
    // Integers of every width and unscoped enumerations are accepted (and
    // range-checked at run time, see the tests above) ...
    static_assert(ShiftCountType<std::size_t>::accepted, "size_t");
    static_assert(ShiftCountType<int>::accepted, "int");
    static_assert(ShiftCountType<unsigned int>::accepted, "unsigned");
    static_assert(ShiftCountType<long>::accepted, "long");
    static_assert(ShiftCountType<long long>::accepted, "long long");
    static_assert(ShiftCountType<unsigned long long>::accepted, "ull");
    static_assert(ShiftCountType<signed char>::accepted, "signed char");
    static_assert(ShiftCountType<PositiveEnumShift>::accepted,
                  "unscoped enum");

    // ... while a floating-point count, which would otherwise be converted
    // to std::size_t implicitly (truncating it, or invoking undefined
    // behaviour for a negative or huge value), is rejected outright,
    // together with every other non-integer type.
    static_assert(ShiftCountType<double>::rejected, "double");
    static_assert(ShiftCountType<float>::rejected, "float");
    static_assert(ShiftCountType<long double>::rejected, "long double");
    static_assert(ShiftCountType<ScopedShiftCount>::rejected, "scoped enum");
    static_assert(ShiftCountType<BigInt>::rejected, "BigInt");
    static_assert(ShiftCountType<const char*>::rejected, "pointer");
    static_assert(ShiftCountType<std::nullptr_t>::rejected, "nullptr");

    SUCCEED();
}

// =============================================================
// Phase 6: Bitwise operations
// =============================================================

TEST(BigIntBitwise, NotPositive) {
    // ~0 = -1
    EXPECT_EQ(~BigInt(0), BigInt(-1));
    // ~1 = -2
    EXPECT_EQ(~BigInt(1), BigInt(-2));
    // ~(-1) = 0
    EXPECT_EQ(~BigInt(-1), BigInt(0));
    // ~(-2) = 1
    EXPECT_EQ(~BigInt(-2), BigInt(1));
}

TEST(BigIntBitwise, DoubleNot) {
    BigInt vals[] = {BigInt(0), BigInt(1), BigInt(-1), BigInt(42),
                     BigInt(-42), BigInt(LLONG_MAX), BigInt(LLONG_MIN)};
    for (const auto& v : vals) {
        EXPECT_EQ(~~v, v);
    }
}

TEST(BigIntBitwise, AndPositive) {
    EXPECT_EQ(BigInt(0xFF) & BigInt(0x0F), BigInt(0x0F));
    EXPECT_EQ(BigInt(0xFF) & BigInt(0), BigInt(0));
    EXPECT_EQ(BigInt(6) & BigInt(3), BigInt(2));
}

TEST(BigIntBitwise, OrPositive) {
    EXPECT_EQ(BigInt(0xF0) | BigInt(0x0F), BigInt(0xFF));
    EXPECT_EQ(BigInt(0) | BigInt(0), BigInt(0));
    EXPECT_EQ(BigInt(6) | BigInt(3), BigInt(7));
}

TEST(BigIntBitwise, XorPositive) {
    EXPECT_EQ(BigInt(0xFF) ^ BigInt(0xFF), BigInt(0));
    EXPECT_EQ(BigInt(0xFF) ^ BigInt(0), BigInt(0xFF));
    EXPECT_EQ(BigInt(6) ^ BigInt(3), BigInt(5));
}

TEST(BigIntBitwise, AndNegative) {
    // -1 & x = x (for positive x, -1 is all ones in two's complement)
    EXPECT_EQ(BigInt(-1) & BigInt(42), BigInt(42));
    // -1 & -1 = -1
    EXPECT_EQ(BigInt(-1) & BigInt(-1), BigInt(-1));
}

TEST(BigIntBitwise, OrNegative) {
    // -1 | x = -1
    EXPECT_EQ(BigInt(-1) | BigInt(42), BigInt(-1));
    // x | 0 = x
    EXPECT_EQ(BigInt(-42) | BigInt(0), BigInt(-42));
}

TEST(BigIntBitwise, XorNegative) {
    // x ^ x = 0
    EXPECT_EQ(BigInt(-42) ^ BigInt(-42), BigInt(0));
    // x ^ 0 = x
    EXPECT_EQ(BigInt(-42) ^ BigInt(0), BigInt(-42));
}

TEST(BigIntBitwise, MultiLimbNegative) {
    BigInt two32(1);
    two32 <<= 32;
    BigInt neg_two32 = -two32;
    BigInt low_mask = two32 - BigInt(1);

    EXPECT_EQ(neg_two32 & BigInt(-1), neg_two32);
    EXPECT_EQ(neg_two32 | BigInt(0), neg_two32);
    EXPECT_EQ(neg_two32 ^ BigInt(0), neg_two32);

    EXPECT_EQ(neg_two32 & low_mask, BigInt(0));
    EXPECT_EQ(neg_two32 | low_mask, BigInt(-1));
    EXPECT_EQ(neg_two32 ^ low_mask, BigInt(-1));
}

TEST(BigIntBitwise, DeMorganAnd) {
    BigInt a(12345);
    BigInt b(-6789);
    // ~(a & b) == (~a) | (~b)
    EXPECT_EQ(~(a & b), (~a) | (~b));
}

TEST(BigIntBitwise, DeMorganOr) {
    BigInt a(-12345);
    BigInt b(6789);
    // ~(a | b) == (~a) & (~b)
    EXPECT_EQ(~(a | b), (~a) & (~b));
}

TEST(BigIntBitwise, XorIdentities) {
    BigInt a(0x12345678);
    BigInt b(0x9ABCDEF0);
    // a ^ b ^ b == a
    EXPECT_EQ(a ^ b ^ b, a);
    // a ^ a == 0
    EXPECT_EQ(a ^ a, BigInt(0));
}

TEST(BigIntBitwise, CompoundAssign) {
    BigInt a(0xFF);
    a &= BigInt(0x0F);
    EXPECT_EQ(a, BigInt(0x0F));

    BigInt b(0xF0);
    b |= BigInt(0x0F);
    EXPECT_EQ(b, BigInt(0xFF));

    BigInt c(0xFF);
    c ^= BigInt(0x0F);
    EXPECT_EQ(c, BigInt(0xF0));
}

// =============================================================
// Phase 7: Random number generation
// =============================================================

TEST(BigIntRandom, Basic) {
    std::mt19937_64 rng(42);
    BigInt upper(100);

    for (int i = 0; i < 1000; ++i) {
        BigInt r = bigint::uniform_random(upper, rng);
        EXPECT_GE(r, BigInt(0));
        EXPECT_LT(r, upper);
    }
}

TEST(BigIntRandom, LargeUpper) {
    std::mt19937_64 rng(12345);
    BigInt upper(std::string("1000000000000000000000000000000"));

    for (int i = 0; i < 100; ++i) {
        BigInt r = bigint::uniform_random(upper, rng);
        EXPECT_GE(r, BigInt(0));
        EXPECT_LT(r, upper);
    }
}

TEST(BigIntRandom, ProducesVariedValues) {
    // An implementation that always returned the same value (0, say) would
    // satisfy the range checks above, so pin down that the result actually
    // varies and that the high bits are not silently cleared.
    std::mt19937_64 rng(2024);
    BigInt upper(std::string("100000000000000000000"));  // 10^20
    std::set<std::string> seen;
    BigInt largest(0);

    for (int i = 0; i < 200; ++i) {
        BigInt r = bigint::uniform_random(upper, rng);
        ASSERT_GE(r, BigInt(0));
        ASSERT_LT(r, upper);
        seen.insert(r.to_string());
        if (r > largest) largest = r;
    }

    EXPECT_GT(seen.size(), static_cast<std::size_t>(100));
    // With 200 draws, all of them landing below upper/2 has probability
    // 2^-200 for a correct generator.
    EXPECT_GT(largest, upper >> 1);
}

TEST(BigIntRandom, DistributionIsRoughlyUniform) {
    // upper = 5 needs 3 bits, so 3 of the 8 maskable values are rejected:
    // this exercises the rejection path and would expose a biased fallback
    // such as taking a remainder instead of resampling.
    std::mt19937_64 rng(7);
    const int kSamples = 5000;
    int counts[5] = {0, 0, 0, 0, 0};

    for (int i = 0; i < kSamples; ++i) {
        BigInt r = bigint::uniform_random(BigInt(5), rng);
        ASSERT_GE(r, BigInt(0));
        ASSERT_LT(r, BigInt(5));
        ++counts[std::stoi(r.to_string())];
    }

    // Expected 1000 per value with a standard deviation of about 28, so
    // these bounds only fire for a genuinely skewed distribution.
    for (int value = 0; value < 5; ++value) {
        EXPECT_GT(counts[value], 800) << "value " << value;
        EXPECT_LT(counts[value], 1200) << "value " << value;
    }
}

TEST(BigIntRandom, WorksWithNarrowerEngines) {
    // The README example uses std::mt19937, whose output is 32 bits wide;
    // std::minstd_rand has a range that is not even a power of two. The
    // distribution has to make full limbs out of either.
    BigInt upper(std::string("100000000000000000000"));  // 10^20

    std::mt19937 mt(42);
    std::set<std::string> seen_mt;
    for (int i = 0; i < 200; ++i) {
        BigInt r = bigint::uniform_random(upper, mt);
        ASSERT_GE(r, BigInt(0));
        ASSERT_LT(r, upper);
        seen_mt.insert(r.to_string());
    }
    EXPECT_GT(seen_mt.size(), static_cast<std::size_t>(100));

    std::minstd_rand lcg(42);
    std::set<std::string> seen_lcg;
    BigInt largest(0);
    for (int i = 0; i < 200; ++i) {
        BigInt r = bigint::uniform_random(upper, lcg);
        ASSERT_GE(r, BigInt(0));
        ASSERT_LT(r, upper);
        seen_lcg.insert(r.to_string());
        if (r > largest) largest = r;
    }
    EXPECT_GT(seen_lcg.size(), static_cast<std::size_t>(100));
    EXPECT_GT(largest, upper >> 1);
}

TEST(BigIntRandom, UpperIsOne) {
    std::mt19937_64 rng(42);
    BigInt upper(1);
    for (int i = 0; i < 100; ++i) {
        BigInt r = bigint::uniform_random(upper, rng);
        EXPECT_EQ(r, BigInt(0));
    }
}

TEST(BigIntRandom, InvalidUpper) {
    std::mt19937_64 rng(42);
    EXPECT_THROW(bigint::uniform_random(BigInt(0), rng),
                 std::invalid_argument);
    EXPECT_THROW(bigint::uniform_random(BigInt(-1), rng),
                 std::invalid_argument);
}

// =============================================================
// Phase 8: Integration / SAPPOROBDD2 use-case tests
// =============================================================

TEST(BigIntIntegration, Factorial) {
    // Compute 20! and verify
    BigInt fact(1);
    for (int i = 2; i <= 20; ++i) {
        fact *= BigInt(i);
    }
    // 20! = 2432902008176640000
    EXPECT_EQ(fact, BigInt(2432902008176640000LL));
    EXPECT_EQ(fact.to_string(), "2432902008176640000");
}

TEST(BigIntIntegration, LargeFactorial) {
    // Compute 50! and verify via string
    BigInt fact(1);
    for (int i = 2; i <= 50; ++i) {
        fact *= BigInt(i);
    }
    EXPECT_EQ(fact.to_string(),
              "30414093201713378043612608166064768844377641568960512000000000000");
}

TEST(BigIntIntegration, PowerOf2) {
    // Compute 2^100
    BigInt pow2(1);
    for (int i = 0; i < 100; ++i) {
        pow2 *= BigInt(2);
    }
    // Also compute via shift
    BigInt pow2_shift(1);
    pow2_shift <<= 100;

    EXPECT_EQ(pow2, pow2_shift);
    EXPECT_EQ(pow2.to_string(), "1267650600228229401496703205376");
}

TEST(BigIntIntegration, FibonacciBig) {
    // Compute fib(100)
    BigInt a(0), b(1);
    for (int i = 2; i <= 100; ++i) {
        BigInt temp = a + b;
        a = b;
        b = temp;
    }
    EXPECT_EQ(b.to_string(), "354224848179261915075");
}

TEST(BigIntIntegration, MixedOps) {
    // (2^64 + 1) * (2^64 - 1) = 2^128 - 1
    BigInt two64(1);
    two64 <<= 64;
    BigInt a = two64 + BigInt(1);
    BigInt b = two64 - BigInt(1);
    BigInt product = a * b;

    BigInt expected(1);
    expected <<= 128;
    expected -= BigInt(1);

    EXPECT_EQ(product, expected);
}

TEST(BigIntIntegration, StringRoundTripManyDigits) {
    // Create a large number and verify round-trip
    std::string big_num = "9" + std::string(99, '0'); // 9 * 10^99
    BigInt a(big_num);
    EXPECT_EQ(a.to_string(), big_num);
}

TEST(BigIntIntegration, CompareWithArithmetic) {
    // Verify that a + b > a when b > 0
    BigInt a(std::string("999999999999999999999999999999"));
    BigInt b(1);
    EXPECT_GT(a + b, a);
    EXPECT_LT(a, a + b);
    EXPECT_EQ(a + b - b, a);
}

// =============================================================
// Phase 9: GMP-compatible conversion API
// =============================================================

namespace {

BigInt pow3_40() {
    BigInt result(1);
    for (int i = 0; i < 40; ++i) result *= BigInt(3);
    return result;
}

}  // namespace

TEST(BigIntBase, ParseWithBase) {
    EXPECT_EQ(BigInt("ff", 16), BigInt(255));
    EXPECT_EQ(BigInt("FF", 16), BigInt(255));
    EXPECT_EQ(BigInt("-101", 2), BigInt(-5));
    EXPECT_EQ(BigInt("+777", 8), BigInt(511));
    EXPECT_EQ(BigInt("zz", 36), BigInt(35 * 36 + 35));
    EXPECT_EQ(BigInt("Zz", 36), BigInt(35 * 36 + 35));
    EXPECT_EQ(BigInt("0", 2), BigInt(0));
    EXPECT_EQ(BigInt("-0000", 7), BigInt(0));
    EXPECT_EQ(BigInt("0010", 2), BigInt(2));
    EXPECT_EQ(BigInt(std::string("1a"), 16), BigInt(26));

    // Multi-limb values through both the bit-group and the chunked path
    EXPECT_EQ(BigInt("1" + std::string(200, '0'), 2), BigInt(1) << 200);
    EXPECT_EQ(BigInt("1" + std::string(40, '0'), 3), pow3_40());
    EXPECT_EQ(BigInt(std::string(40, '2'), 3) + BigInt(1), pow3_40());

    // Base 10 is the default and unchanged
    EXPECT_EQ(BigInt("12345678901234567890"),
              BigInt("12345678901234567890", 10));
    EXPECT_EQ(BigInt(std::string("-42")), BigInt(-42));
}

TEST(BigIntBase, ParseRejectsDigitsOutsideBase) {
    EXPECT_THROW(BigInt("129", 8), std::invalid_argument);
    EXPECT_THROW(BigInt("2", 2), std::invalid_argument);
    EXPECT_THROW(BigInt("g", 16), std::invalid_argument);
    EXPECT_THROW(BigInt("a", 10), std::invalid_argument);
    // No base prefixes, whitespace or separators in any base
    EXPECT_THROW(BigInt("0x10", 16), std::invalid_argument);
    EXPECT_THROW(BigInt(" 1", 2), std::invalid_argument);
    EXPECT_THROW(BigInt("1 ", 2), std::invalid_argument);
    EXPECT_THROW(BigInt("1_0", 2), std::invalid_argument);
    EXPECT_THROW(BigInt("", 16), std::invalid_argument);
    EXPECT_THROW(BigInt("-", 16), std::invalid_argument);
    EXPECT_THROW(BigInt("+-1", 16), std::invalid_argument);
}

TEST(BigIntBase, ParseRejectsInvalidBase) {
    const int bases[] = {-16, -1, 0, 1, 37, 100};
    for (int base : bases) {
        EXPECT_THROW(BigInt("1", base), std::invalid_argument) << base;
        EXPECT_THROW(BigInt(std::string("1"), base), std::invalid_argument)
            << base;
    }
}

TEST(BigIntBase, CStringConstructor) {
    EXPECT_EQ(BigInt("123"), BigInt(123));
    EXPECT_EQ(BigInt("-42"), BigInt(-42));
    EXPECT_EQ(BigInt("+7"), BigInt(7));
    EXPECT_THROW(BigInt("12a"), std::invalid_argument);
    EXPECT_THROW(BigInt(""), std::invalid_argument);

    // A null pointer is an error, not undefined behaviour. (The cast keeps
    // the first statement an expression: BigInt(null_string) alone would
    // declare a variable.)
    const char* null_string = nullptr;
    EXPECT_THROW(static_cast<void>(BigInt(null_string)),
                 std::invalid_argument);
    EXPECT_THROW(static_cast<void>(BigInt(nullptr)), std::invalid_argument);

    // A C string ends at the first NUL; a std::string does not
    EXPECT_EQ(BigInt("12\0" "34"), BigInt(12));
    EXPECT_THROW(BigInt(std::string("12\0" "34", 5)), std::invalid_argument);
}

TEST(BigIntBase, GetStrBases) {
    EXPECT_EQ(BigInt(255).get_str(16), "ff");
    EXPECT_EQ(BigInt(255).get_str(-16), "FF");
    EXPECT_EQ(BigInt(5).get_str(2), "101");
    EXPECT_EQ(BigInt(-5).get_str(2), "-101");
    EXPECT_EQ(BigInt(511).get_str(8), "777");
    EXPECT_EQ(BigInt(1295).get_str(36), "zz");
    EXPECT_EQ(BigInt(-1295).get_str(-36), "-ZZ");
    EXPECT_EQ(BigInt(100).get_str(), "100");
    EXPECT_EQ(BigInt(-100).get_str(10), "-100");

    const int bases[] = {2, 3, 8, 10, 16, 36, -2, -16, -36};
    for (int base : bases) {
        EXPECT_EQ(BigInt(0).get_str(base), "0") << base;
        EXPECT_EQ(BigInt(1).get_str(base), "1") << base;
        EXPECT_EQ(BigInt(-1).get_str(base), "-1") << base;
    }

    // Multi-limb values: bit groups that cross limb boundaries (base 32
    // uses 5-bit digits) and chunk padding in the non power-of-two path.
    EXPECT_EQ(((BigInt(1) << 64) + BigInt(1)).get_str(16), "10000000000000001");
    EXPECT_EQ((BigInt(1) << 100).get_str(2), "1" + std::string(100, '0'));
    EXPECT_EQ((BigInt(1) << 32).get_str(32), "4000000");
    EXPECT_EQ(((BigInt(1) << 64) - BigInt(1)).get_str(8),
              "1" + std::string(21, '7'));
    EXPECT_EQ(pow3_40().get_str(3), "1" + std::string(40, '0'));
    EXPECT_EQ((pow3_40() - BigInt(1)).get_str(3), std::string(40, '2'));
    EXPECT_EQ((pow3_40() + BigInt(1)).get_str(3),
              "1" + std::string(39, '0') + "1");

    // The older names are aliases
    BigInt v("-123456789012345678901234567890");
    EXPECT_EQ(v.to_string(), v.get_str(10));
    EXPECT_EQ(v.to_hex_upper(), v.get_str(-16));
}

TEST(BigIntBase, GetStrRejectsInvalidBase) {
    const int bases[] = {0, 1, -1, 37, -37};
    for (int base : bases) {
        EXPECT_THROW(BigInt(1).get_str(base), std::invalid_argument) << base;
        EXPECT_THROW(BigInt(0).get_str(base), std::invalid_argument) << base;
    }
}

TEST(BigIntConvert, BitLength) {
    EXPECT_EQ(BigInt(0).bit_length(), 0u);
    EXPECT_EQ(BigInt(1).bit_length(), 1u);
    EXPECT_EQ(BigInt(2).bit_length(), 2u);
    EXPECT_EQ(BigInt(3).bit_length(), 2u);
    EXPECT_EQ(BigInt(255).bit_length(), 8u);
    EXPECT_EQ(BigInt(256).bit_length(), 9u);
    EXPECT_EQ(BigInt(0xFFFFFFFFU).bit_length(), 32u);
    EXPECT_EQ(BigInt(0x100000000LL).bit_length(), 33u);
    EXPECT_EQ(BigInt(-0x100000000LL).bit_length(), 33u);
    EXPECT_EQ((BigInt(1) << 100).bit_length(), 101u);
    EXPECT_EQ(((BigInt(1) << 100) - BigInt(1)).bit_length(), 100u);
}

namespace {

// Checks one fits_*_p predicate at and around both ends of its type.
template<typename T>
void check_fits(bool (BigInt::*fits)() const, const char* name) {
    SCOPED_TRACE(name);
    BigInt max(static_cast<unsigned long long>(std::numeric_limits<T>::max()));
    BigInt min(static_cast<long long>(std::numeric_limits<T>::min()));

    EXPECT_TRUE((max.*fits)());
    EXPECT_FALSE(((max + BigInt(1)).*fits)());
    EXPECT_TRUE((min.*fits)());
    EXPECT_FALSE(((min - BigInt(1)).*fits)());
    EXPECT_TRUE((BigInt(0).*fits)());
    EXPECT_TRUE((BigInt(1).*fits)());
    EXPECT_EQ((BigInt(-1).*fits)(), std::numeric_limits<T>::is_signed);
    EXPECT_FALSE(((BigInt(1) << 100).*fits)());
    EXPECT_FALSE(((BigInt(-1) << 100).*fits)());
}

}  // namespace

TEST(BigIntConvert, FitsPredicates) {
    check_fits<unsigned long>(&BigInt::fits_ulong_p, "fits_ulong_p");
    check_fits<long>(&BigInt::fits_slong_p, "fits_slong_p");
    check_fits<unsigned int>(&BigInt::fits_uint_p, "fits_uint_p");
    check_fits<int>(&BigInt::fits_sint_p, "fits_sint_p");
    check_fits<unsigned short>(&BigInt::fits_ushort_p, "fits_ushort_p");
    check_fits<short>(&BigInt::fits_sshort_p, "fits_sshort_p");
}

TEST(BigIntConvert, GetUi) {
    const unsigned long max = std::numeric_limits<unsigned long>::max();
    EXPECT_EQ(BigInt(0).get_ui(), 0UL);
    EXPECT_EQ(BigInt(42).get_ui(), 42UL);
    EXPECT_EQ(BigInt(max).get_ui(), max);
    // The sign is ignored, as by mpz_get_ui()
    EXPECT_EQ(BigInt(-42).get_ui(), 42UL);
    // Beyond the range only the low bits come back
    EXPECT_EQ((BigInt(max) + BigInt(1)).get_ui(), 0UL);
    EXPECT_EQ((BigInt(1) << 100).get_ui(), 0UL);
    EXPECT_EQ(((BigInt(1) << 100) + BigInt(7)).get_ui(), 7UL);
    EXPECT_EQ(((BigInt(-1) << 100) - BigInt(7)).get_ui(), 7UL);
}

TEST(BigIntConvert, GetSi) {
    const long max = std::numeric_limits<long>::max();
    const long min = std::numeric_limits<long>::min();
    EXPECT_EQ(BigInt(0).get_si(), 0L);
    EXPECT_EQ(BigInt(42).get_si(), 42L);
    EXPECT_EQ(BigInt(-42).get_si(), -42L);
    EXPECT_EQ(BigInt(max).get_si(), max);
    EXPECT_EQ(BigInt(min).get_si(), min);
    // Beyond the range the low bits come back with the sign of the value,
    // which is what mpz_get_si() does
    EXPECT_EQ(((BigInt(1) << 100) + BigInt(5)).get_si(), 5L);
    EXPECT_EQ(((BigInt(-1) << 100) - BigInt(5)).get_si(), -5L);
    EXPECT_EQ((BigInt(max) + BigInt(1)).get_si(), 0L);
    EXPECT_EQ((BigInt(min) - BigInt(1)).get_si(), -1L);
}

TEST(BigIntConvert, GetD) {
    const double inf = std::numeric_limits<double>::infinity();
    EXPECT_EQ(BigInt(0).get_d(), 0.0);
    EXPECT_EQ(BigInt(1).get_d(), 1.0);
    EXPECT_EQ(BigInt(-1).get_d(), -1.0);
    EXPECT_EQ(BigInt(123456789).get_d(), 123456789.0);

    // Beyond 53 bits the value is truncated toward zero, not rounded
    const long long two53 = 1LL << 53;
    EXPECT_EQ(BigInt(two53).get_d(), 9007199254740992.0);
    EXPECT_EQ(BigInt(two53 + 1).get_d(), 9007199254740992.0);
    EXPECT_EQ(BigInt(two53 + 3).get_d(), 9007199254740994.0);
    EXPECT_EQ(BigInt(-(two53 + 1)).get_d(), -9007199254740992.0);
    EXPECT_EQ(BigInt(-(two53 + 3)).get_d(), -9007199254740994.0);

    // Around the top of the double range
    EXPECT_EQ((BigInt(1) << 1023).get_d(), std::ldexp(1.0, 1023));
    EXPECT_EQ(((BigInt(1) << 1024) - BigInt(1)).get_d(),
              std::numeric_limits<double>::max());
    EXPECT_EQ((BigInt(1) << 1024).get_d(), inf);
    EXPECT_EQ((BigInt(-1) << 1024).get_d(), -inf);
    EXPECT_EQ((BigInt(1) << 5000).get_d(), inf);

    // A decimal value lands within one unit in the last place of the
    // correctly rounded double
    BigInt big("123456789012345678901234567890");
    const double reference = 1.2345678901234568e29;
    EXPECT_NEAR(big.get_d(), reference, reference * 2.3e-16);
    EXPECT_NEAR((-big).get_d(), -reference, reference * 2.3e-16);
}

TEST(BigIntConvert, GetD2exp) {
    long exponent = 99;
    EXPECT_EQ(BigInt(0).get_d_2exp(&exponent), 0.0);
    EXPECT_EQ(exponent, 0L);
    EXPECT_EQ(BigInt(1).get_d_2exp(&exponent), 0.5);
    EXPECT_EQ(exponent, 1L);
    EXPECT_EQ(BigInt(3).get_d_2exp(&exponent), 0.75);
    EXPECT_EQ(exponent, 2L);
    EXPECT_EQ(BigInt(-3).get_d_2exp(&exponent), -0.75);
    EXPECT_EQ(exponent, 2L);
    EXPECT_EQ((BigInt(1) << 2000).get_d_2exp(&exponent), 0.5);
    EXPECT_EQ(exponent, 2001L);
    EXPECT_EQ(((BigInt(1) << 2000) + (BigInt(1) << 1999)).get_d_2exp(&exponent),
              0.75);
    EXPECT_EQ(exponent, 2001L);

    // Values of up to 53 bits are reconstructed exactly
    const long long values[] = {1, 2, 3, 12345, (1LL << 53) - 1,
                                -(1LL << 52) - 1, -7};
    for (long long v : values) {
        double d = BigInt(v).get_d_2exp(&exponent);
        EXPECT_GE(std::fabs(d), 0.5) << v;
        EXPECT_LT(std::fabs(d), 1.0) << v;
        EXPECT_EQ(std::ldexp(d, static_cast<int>(exponent)),
                  static_cast<double>(v)) << v;
    }

    // The ratio of two values far beyond the double range, without any
    // division on BigInt itself
    BigInt a = BigInt(3) << 2000;
    BigInt b = BigInt(1) << 2001;
    long ea = 0;
    long eb = 0;
    double da = a.get_d_2exp(&ea);
    double db = b.get_d_2exp(&eb);
    EXPECT_EQ(std::ldexp(da / db, static_cast<int>(ea - eb)), 1.5);
}

TEST(BigIntConvert, SgnAndCmp) {
    EXPECT_EQ(sgn(BigInt(-5)), -1);
    EXPECT_EQ(sgn(BigInt(0)), 0);
    EXPECT_EQ(sgn(BigInt(7)), 1);
    EXPECT_EQ(bigint::sgn(BigInt(-1) << 100), -1);

    EXPECT_EQ(cmp(BigInt(1), BigInt(2)), -1);
    EXPECT_EQ(cmp(BigInt(2), BigInt(1)), 1);
    EXPECT_EQ(cmp(BigInt(3), BigInt(3)), 0);
    EXPECT_EQ(cmp(BigInt(-1), BigInt(-2)), 1);
    EXPECT_EQ(bigint::cmp(BigInt(-1) << 100, BigInt(1)), -1);
}

TEST(BigIntHash, ConsistentWithEqualityAndUsableInContainers) {
    std::hash<BigInt> hash;
    BigInt a("123456789012345678901234567890");
    BigInt b = (a + BigInt(1)) - BigInt(1);
    EXPECT_EQ(hash(a), hash(b));
    EXPECT_EQ(hash(BigInt(0)), hash(BigInt("-0")));
    EXPECT_EQ(hash(BigInt(-7)), hash(BigInt("-7")));
    EXPECT_EQ(hash(BigInt(1) << 64), hash(BigInt("18446744073709551616")));

    std::unordered_set<BigInt> seen;
    std::set<std::size_t> distinct_hashes;
    for (int i = 0; i < 1000; ++i) {
        BigInt v = (BigInt(i) << 40) + BigInt(i);
        seen.insert(v);
        seen.insert(-v);
        distinct_hashes.insert(hash(v));
        distinct_hashes.insert(hash(-v));
    }
    EXPECT_EQ(seen.size(), 1999u);  // +0 and -0 are the same value
    EXPECT_EQ(seen.count((BigInt(5) << 40) + BigInt(5)), 1u);
    EXPECT_EQ(seen.count(-((BigInt(5) << 40) + BigInt(5))), 1u);
    EXPECT_EQ(seen.count(BigInt(5) << 40), 0u);
    // Not a requirement of std::hash, but a degenerate hash would make
    // the containers useless
    EXPECT_GT(distinct_hashes.size(), 1900u);
}

// =============================================================
// Phase 10: Randomized property tests
// =============================================================
//
// The hand-picked cases above cannot reach every limb-boundary path, so
// these tests draw values from a fixed-seed generator and check algebraic
// identities that hold for every integer. No oracle is needed: each
// identity ties two independent code paths together (multiplication to
// shifting, bitwise operations to addition, and so on), so a wrong result
// on either side breaks it. The seed is fixed, so a failure is
// reproducible and the printed operands can be turned into a regular test.

namespace {

class ValueGenerator {
public:
    explicit ValueGenerator(std::uint64_t seed) : rng_(seed) {}

    // A limb drawn from the boundary values most likely to expose carry,
    // borrow and sign-extension mistakes, or from the full range.
    std::uint32_t limb() {
        switch (rng_() % 8) {
            case 0: return 0;
            case 1: return 1;
            case 2: return 0xFFFFFFFFU;
            case 3: return 0x80000000U;
            case 4: return 0x7FFFFFFFU;
            default: return static_cast<std::uint32_t>(rng_());
        }
    }

    // A value of up to max_limbs limbs assembled from limb() patterns, or a
    // power of two plus a small offset; either sign. Zero and single-limb
    // values come out regularly because 0 is one of the limb patterns.
    BigInt value(int max_limbs) {
        BigInt v;
        if (rng_() % 4 == 0) {
            std::size_t k = static_cast<std::size_t>(
                rng_() % static_cast<std::uint64_t>(32 * max_limbs + 1));
            v = BigInt(1) << k;
            v += BigInt(static_cast<int>(rng_() % 7) - 3);
        } else {
            int limbs = static_cast<int>(
                rng_() % static_cast<std::uint64_t>(max_limbs + 1));
            for (int i = 0; i < limbs; ++i) {
                v <<= 32;
                v += BigInt(limb());
            }
        }
        if (rng_() % 2 == 0) v = -v;
        return v;
    }

    // A shift count in [0, max_shift], biased toward limb boundaries.
    std::size_t shift(std::size_t max_shift) {
        static const std::size_t boundary[] = {
            0, 1, 31, 32, 33, 63, 64, 65, 95, 96, 97, 127, 128, 129};
        std::size_t s = (rng_() % 2 == 0)
            ? boundary[rng_() % 14]
            : static_cast<std::size_t>(rng_() % (max_shift + 1));
        return s < max_shift ? s : max_shift;
    }

    std::uint64_t bits() { return rng_(); }

private:
    std::mt19937_64 rng_;
};

const int kPropertyIterations = 2000;
const std::uint64_t kPropertySeed = 20260912ULL;

}  // namespace

TEST(BigIntProperty, AdditionAndSubtraction) {
    ValueGenerator gen(kPropertySeed);
    for (int i = 0; i < kPropertyIterations; ++i) {
        BigInt a = gen.value(6);
        BigInt b = gen.value(6);
        BigInt c = gen.value(6);

        ASSERT_EQ((a + b) - b, a);
        ASSERT_EQ(a - b, a + (-b));
        ASSERT_EQ(a + b, b + a);
        ASSERT_EQ((a + b) + c, a + (b + c));
        ASSERT_EQ(a - a, BigInt(0));
        ASSERT_EQ(a + BigInt(0), a);
        ASSERT_EQ(-(-a), a);
        ASSERT_EQ(a + (-a), BigInt(0));

        BigInt sum(a);
        sum += b;
        ASSERT_EQ(sum, a + b);
        BigInt diff(a);
        diff -= b;
        ASSERT_EQ(diff, a - b);
        BigInt twice(a);
        twice += twice;
        ASSERT_EQ(twice, a + a);
    }
}

TEST(BigIntProperty, Multiplication) {
    ValueGenerator gen(kPropertySeed + 1);
    for (int i = 0; i < kPropertyIterations; ++i) {
        BigInt a = gen.value(5);
        BigInt b = gen.value(5);
        BigInt c = gen.value(5);
        std::size_t k = gen.shift(100);

        ASSERT_EQ(a * b, b * a);
        ASSERT_EQ((a * b) * c, a * (b * c));
        ASSERT_EQ((a + b) * c, a * c + b * c);
        ASSERT_EQ(a * BigInt(1), a);
        ASSERT_EQ(a * BigInt(0), BigInt(0));
        ASSERT_EQ(a * BigInt(-1), -a);
        ASSERT_EQ((a * b).sign(), a.sign() * b.sign());
        // Multiplying by a power of two is a left shift.
        ASSERT_EQ(a * (BigInt(1) << k), a << k);

        BigInt product(a);
        product *= b;
        ASSERT_EQ(product, a * b);
        BigInt square(a);
        square *= square;
        ASSERT_EQ(square, a * a);
    }
}

TEST(BigIntProperty, Shifts) {
    ValueGenerator gen(kPropertySeed + 2);
    for (int i = 0; i < kPropertyIterations; ++i) {
        BigInt a = gen.value(6);
        std::size_t j = gen.shift(100);
        std::size_t k = gen.shift(100);

        ASSERT_EQ((a << k) >> k, a);
        ASSERT_EQ((a << j) << k, a << (j + k));
        ASSERT_EQ((a >> j) >> k, a >> (j + k));
        ASSERT_EQ(a << 0, a);
        ASSERT_EQ(a >> 0, a);

        // A right shift is floor division by 2^k, for negative values too:
        // q * 2^k <= a < (q + 1) * 2^k.
        BigInt power = BigInt(1) << k;
        BigInt quotient = a >> k;
        ASSERT_LE(quotient * power, a) << "a=" << a << " k=" << k;
        ASSERT_LT(a, (quotient + BigInt(1)) * power) << "a=" << a << " k=" << k;
        // The bits shifted out are the low k bits, which & must agree on.
        ASSERT_EQ(a - (quotient << k), a & (power - BigInt(1)))
            << "a=" << a << " k=" << k;

        BigInt left(a);
        left <<= k;
        ASSERT_EQ(left, a << k);
        BigInt right(a);
        right >>= k;
        ASSERT_EQ(right, a >> k);
    }
}

TEST(BigIntProperty, Bitwise) {
    ValueGenerator gen(kPropertySeed + 3);
    const BigInt zero(0);
    const BigInt minus_one(-1);
    for (int i = 0; i < kPropertyIterations; ++i) {
        BigInt a = gen.value(6);
        BigInt b = gen.value(6);
        BigInt c = gen.value(6);

        // Two's complement ties the bitwise operators to arithmetic.
        ASSERT_EQ(~a, -a - BigInt(1));
        ASSERT_EQ((a & b) + (a | b), a + b);
        ASSERT_EQ(a ^ b, (a | b) - (a & b));

        ASSERT_EQ(~~a, a);
        ASSERT_EQ(a & b, b & a);
        ASSERT_EQ(a | b, b | a);
        ASSERT_EQ(a ^ b, b ^ a);
        ASSERT_EQ((a & b) & c, a & (b & c));
        ASSERT_EQ((a | b) | c, a | (b | c));
        ASSERT_EQ((a ^ b) ^ c, a ^ (b ^ c));
        ASSERT_EQ(a & (b | c), (a & b) | (a & c));
        ASSERT_EQ(a | (b & c), (a | b) & (a | c));
        ASSERT_EQ(~(a & b), ~a | ~b);
        ASSERT_EQ(~(a | b), ~a & ~b);
        ASSERT_EQ((a ^ b) ^ b, a);

        ASSERT_EQ(a & a, a);
        ASSERT_EQ(a | a, a);
        ASSERT_EQ(a ^ a, zero);
        ASSERT_EQ(a & zero, zero);
        ASSERT_EQ(a | zero, a);
        ASSERT_EQ(a ^ zero, a);
        ASSERT_EQ(a & minus_one, a);
        ASSERT_EQ(a | minus_one, minus_one);
        ASSERT_EQ(a ^ minus_one, ~a);

        BigInt x(a);
        x &= b;
        ASSERT_EQ(x, a & b);
        BigInt y(a);
        y |= b;
        ASSERT_EQ(y, a | b);
        BigInt z(a);
        z ^= b;
        ASSERT_EQ(z, a ^ b);
        BigInt w(a);
        w ^= w;
        ASSERT_EQ(w, zero);
    }
}

TEST(BigIntProperty, Comparison) {
    ValueGenerator gen(kPropertySeed + 4);
    for (int i = 0; i < kPropertyIterations; ++i) {
        BigInt a = gen.value(6);
        BigInt b = gen.value(6);
        BigInt c = gen.value(6);

        // The comparison operators must agree with the sign of a - b.
        int s = (a - b).sign();
        ASSERT_EQ(a < b, s < 0);
        ASSERT_EQ(a > b, s > 0);
        ASSERT_EQ(a <= b, s <= 0);
        ASSERT_EQ(a >= b, s >= 0);
        ASSERT_EQ(a == b, s == 0);
        ASSERT_EQ(a != b, s != 0);

        ASSERT_EQ(a < b, b > a);
        ASSERT_EQ(a <= b, !(b < a));
        if (a < b) {
            ASSERT_LT(a + c, b + c);
        }

        ASSERT_GE(abs(a), BigInt(0));
        ASSERT_EQ(abs(a), a.sign() < 0 ? -a : a);
        ASSERT_EQ(a.sign(), a.is_zero() ? 0 : (a < BigInt(0) ? -1 : 1));
        ASSERT_EQ(static_cast<bool>(a), !a.is_zero());
    }
}

TEST(BigIntProperty, StringRoundTrip) {
    ValueGenerator gen(kPropertySeed + 5);
    for (int i = 0; i < kPropertyIterations; ++i) {
        BigInt a = gen.value(8);

        std::string dec = a.to_string();
        ASSERT_EQ(BigInt(dec), a);
        ASSERT_EQ(a.get_str(), dec);
        std::size_t first_digit = (dec[0] == '-') ? 1 : 0;
        ASSERT_EQ(dec[0] == '-', a.sign() < 0) << dec;
        if (a.is_zero()) {
            ASSERT_EQ(dec, "0");
        } else {
            ASSERT_NE(dec[first_digit], '0') << dec;
        }

        // Re-read the hexadecimal form with shifts and additions, which are
        // independent of the decimal conversion.
        std::string hex = a.to_hex_upper();
        first_digit = (hex[0] == '-') ? 1 : 0;
        ASSERT_EQ(hex[0] == '-', a.sign() < 0) << hex;
        BigInt from_hex;
        for (std::size_t pos = first_digit; pos < hex.size(); ++pos) {
            char ch = hex[pos];
            int digit = (ch >= '0' && ch <= '9') ? ch - '0'
                      : (ch >= 'A' && ch <= 'F') ? ch - 'A' + 10 : -1;
            ASSERT_NE(digit, -1) << hex;
            from_hex <<= 4;
            from_hex += BigInt(digit);
        }
        if (first_digit == 1) from_hex = -from_hex;
        ASSERT_EQ(from_hex, a) << hex;
        if (!a.is_zero()) {
            ASSERT_NE(hex[first_digit], '0') << hex;
        }

        std::ostringstream oss;
        oss << a;
        std::istringstream iss(oss.str());
        BigInt back;
        iss >> back;
        ASSERT_FALSE(iss.fail());
        ASSERT_EQ(back, a);
    }
}

TEST(BigIntProperty, BaseRoundTrip) {
    ValueGenerator gen(kPropertySeed + 8);
    for (int i = 0; i < kPropertyIterations; ++i) {
        BigInt a = gen.value(8);
        int base = 2 + static_cast<int>(gen.bits() % 35);

        std::string lower = a.get_str(base);
        std::string upper = a.get_str(-base);
        ASSERT_EQ(BigInt(lower, base), a) << base;
        ASSERT_EQ(BigInt(upper, base), a) << base;
        ASSERT_EQ(BigInt(lower.c_str(), base), a) << base;

        // The two spellings differ only in case
        std::string folded = upper;
        for (std::size_t pos = 0; pos < folded.size(); ++pos) {
            if (folded[pos] >= 'A' && folded[pos] <= 'Z') {
                folded[pos] = static_cast<char>(folded[pos] - 'A' + 'a');
            }
        }
        ASSERT_EQ(folded, lower) << base;

        // Canonical form: sign only when negative, no leading zero, and
        // every character a digit of the base
        std::size_t first_digit = (lower[0] == '-') ? 1 : 0;
        ASSERT_EQ(first_digit == 1, a.sign() < 0) << lower;
        if (a.is_zero()) {
            ASSERT_EQ(lower, "0");
        } else {
            ASSERT_NE(lower[first_digit], '0') << lower;
        }
        for (std::size_t pos = first_digit; pos < lower.size(); ++pos) {
            char ch = lower[pos];
            int digit = (ch >= '0' && ch <= '9') ? ch - '0'
                      : (ch >= 'a' && ch <= 'z') ? ch - 'a' + 10 : 99;
            ASSERT_LT(digit, base) << lower;
        }

        // In base 2 the digit count is the bit length
        ASSERT_EQ(a.get_str(2).size() - (a.sign() < 0 ? 1 : 0),
                  a.is_zero() ? 1u : a.bit_length());
    }
}

#if defined(__SIZEOF_INT128__)
// =============================================================
// Phase 11: Differential tests against the compiler's 128-bit integers
// =============================================================
//
// GCC and Clang provide __int128 as an extension. Values of up to 126 bits
// span four limbs, which is enough to reach every limb-boundary path in
// the arithmetic, shift and two's complement bitwise code, with the
// compiler's own arithmetic as an independent oracle. The whole section
// compiles out on a compiler without the extension.

namespace {

__extension__ typedef __int128 Int128;
__extension__ typedef unsigned __int128 UInt128;

UInt128 magnitude_of(Int128 v) {
    // Negate on the unsigned type: -v would overflow for the minimum.
    return v < 0 ? UInt128(0) - static_cast<UInt128>(v)
                 : static_cast<UInt128>(v);
}

std::string to_decimal(Int128 v) {
    if (v == 0) return "0";
    UInt128 magnitude = magnitude_of(v);
    std::string digits;
    while (magnitude != 0) {
        digits += static_cast<char>('0' + static_cast<int>(magnitude % 10));
        magnitude /= 10;
    }
    if (v < 0) digits += '-';
    std::reverse(digits.begin(), digits.end());
    return digits;
}

int bit_length_of(Int128 v) {
    UInt128 magnitude = magnitude_of(v);
    int bits = 0;
    while (magnitude != 0) {
        ++bits;
        magnitude >>= 1;
    }
    return bits;
}

BigInt from_int128(Int128 v) { return BigInt(to_decimal(v)); }

class Int128Generator {
public:
    explicit Int128Generator(std::uint64_t seed) : gen_(seed) {}

    // A value whose magnitude has at most max_bits bits (max_bits <= 126),
    // built from limb patterns or as a power of two plus a small offset.
    Int128 value(int max_bits) {
        Int128 v;
        if (gen_.bits() % 4 == 0) {
            int k = static_cast<int>(gen_.bits() % static_cast<std::uint64_t>(max_bits));
            v = (static_cast<Int128>(1) << k) +
                (static_cast<int>(gen_.bits() % 7) - 3);
        } else {
            UInt128 m = 0;
            int limbs = 1 + static_cast<int>(gen_.bits() % 4);
            for (int i = 0; i < limbs; ++i) {
                m = (m << 32) | gen_.limb();
            }
            m &= (UInt128(1) << max_bits) - 1;
            v = static_cast<Int128>(m);
        }
        return (gen_.bits() % 2 == 0) ? v : -v;
    }

    std::uint64_t bits() { return gen_.bits(); }

private:
    ValueGenerator gen_;
};

}  // namespace

TEST(BigIntDifferential, Int128Arithmetic) {
    Int128Generator gen(kPropertySeed + 6);
    for (int i = 0; i < kPropertyIterations; ++i) {
        Int128 x = gen.value(126);
        Int128 y = gen.value(126);
        BigInt a = from_int128(x);
        BigInt b = from_int128(y);

        ASSERT_EQ(a.to_string(), to_decimal(x));
        ASSERT_EQ((a + b).to_string(), to_decimal(x + y));
        ASSERT_EQ((a - b).to_string(), to_decimal(x - y));
        ASSERT_EQ((-a).to_string(), to_decimal(-x));
        ASSERT_EQ(abs(a).to_string(), to_decimal(x < 0 ? -x : x));

        ASSERT_EQ(a < b, x < y);
        ASSERT_EQ(a <= b, x <= y);
        ASSERT_EQ(a == b, x == y);
        ASSERT_EQ(a.sign(), x < 0 ? -1 : (x > 0 ? 1 : 0));

        // Keep the factors to 63 bits so that the product fits in 127.
        Int128 p = gen.value(63);
        Int128 q = gen.value(63);
        ASSERT_EQ((from_int128(p) * from_int128(q)).to_string(),
                  to_decimal(p * q));

        if (x >= LLONG_MIN && x <= LLONG_MAX) {
            ASSERT_EQ(BigInt(static_cast<long long>(x)), a);
        }

        // Conversions back to the built-in types
        ASSERT_EQ(a.bit_length(), static_cast<std::size_t>(bit_length_of(x)));
        ASSERT_EQ(a.fits_slong_p(), x >= LONG_MIN && x <= LONG_MAX);
        ASSERT_EQ(a.fits_ulong_p(),
                  x >= 0 && x <= static_cast<Int128>(ULONG_MAX));
        ASSERT_EQ(a.fits_sint_p(), x >= INT_MIN && x <= INT_MAX);
        ASSERT_EQ(a.fits_uint_p(),
                  x >= 0 && x <= static_cast<Int128>(UINT_MAX));
        ASSERT_EQ(a.fits_sshort_p(), x >= SHRT_MIN && x <= SHRT_MAX);
        ASSERT_EQ(a.fits_ushort_p(), x >= 0 && x <= USHRT_MAX);
        ASSERT_EQ(a.get_ui(), static_cast<unsigned long>(magnitude_of(x)));
        if (a.fits_slong_p()) {
            ASSERT_EQ(a.get_si(), static_cast<long>(x));
        }
        ASSERT_EQ(sgn(a), x < 0 ? -1 : (x > 0 ? 1 : 0));
        ASSERT_EQ(cmp(a, b), x < y ? -1 : (x > y ? 1 : 0));

        // get_d() keeps the 53 most significant bits and drops the rest
        {
            UInt128 kept = magnitude_of(x);
            int bits = bit_length_of(x);
            if (bits > 53) {
                kept >>= (bits - 53);
                kept <<= (bits - 53);
            }
            double expected = static_cast<double>(kept);
            if (x < 0) expected = -expected;
            ASSERT_EQ(a.get_d(), expected);
            long exponent = 0;
            double d = a.get_d_2exp(&exponent);
            ASSERT_EQ(std::ldexp(d, static_cast<int>(exponent)), expected);
            if (x != 0) {
                ASSERT_EQ(exponent, static_cast<long>(bits));
                ASSERT_GE(std::fabs(d), 0.5);
                ASSERT_LT(std::fabs(d), 1.0);
            }
        }
    }
}

TEST(BigIntDifferential, Int128BitwiseAndShifts) {
    Int128Generator gen(kPropertySeed + 7);
    for (int i = 0; i < kPropertyIterations; ++i) {
        Int128 x = gen.value(126);
        Int128 y = gen.value(126);
        BigInt a = from_int128(x);
        BigInt b = from_int128(y);

        ASSERT_EQ((a & b).to_string(), to_decimal(x & y));
        ASSERT_EQ((a | b).to_string(), to_decimal(x | y));
        ASSERT_EQ((a ^ b).to_string(), to_decimal(x ^ y));
        ASSERT_EQ((~a).to_string(), to_decimal(~x));

        // Left shift as a multiplication, which is well-defined for a
        // negative value and cannot overflow within the room left.
        int room = 126 - bit_length_of(x);
        int k = static_cast<int>(gen.bits() % static_cast<std::uint64_t>(room + 1));
        Int128 shifted_left = x * (static_cast<Int128>(1) << k);
        ASSERT_EQ((a << static_cast<std::size_t>(k)).to_string(),
                  to_decimal(shifted_left));

        // GCC and Clang implement >> on a negative value as an arithmetic
        // shift, which is the floor semantics BigInt promises.
        int r = static_cast<int>(gen.bits() % 128);
        ASSERT_EQ((a >> static_cast<std::size_t>(r)).to_string(),
                  to_decimal(x >> r));
    }
}
#endif  // __SIZEOF_INT128__
