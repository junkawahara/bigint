#include <bigint/bigint.hpp>
#include <gtest/gtest.h>

#include <climits>
#include <limits>
#include <random>
#include <sstream>
#include <string>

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

    BigInt b(-42);
    EXPECT_EQ(b.sign(), -1);

    BigInt c(0);
    EXPECT_TRUE(c.is_zero());
}

TEST(BigIntConstruct, FromUnsignedInt) {
    BigInt a(42u);
    EXPECT_EQ(a.sign(), 1);

    BigInt b(0u);
    EXPECT_TRUE(b.is_zero());

    // Max unsigned int
    BigInt c(std::numeric_limits<unsigned int>::max());
    EXPECT_EQ(c.sign(), 1);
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

    BigInt b(-1234567890123LL);
    EXPECT_EQ(b.sign(), -1);

    BigInt c(0LL);
    EXPECT_TRUE(c.is_zero());

    // LLONG_MIN edge case
    BigInt d(LLONG_MIN);
    EXPECT_EQ(d.sign(), -1);

    // LLONG_MAX
    BigInt e(LLONG_MAX);
    EXPECT_EQ(e.sign(), 1);
}

TEST(BigIntConstruct, FromUnsignedLongLong) {
    BigInt a(1234567890123ULL);
    EXPECT_EQ(a.sign(), 1);

    BigInt b(0ULL);
    EXPECT_TRUE(b.is_zero());

    // ULLONG_MAX
    BigInt c(ULLONG_MAX);
    EXPECT_EQ(c.sign(), 1);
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

TEST(BigIntShift, RightShiftCrossLimb) {
    BigInt a(1);
    a <<= 64;  // = 2^64
    EXPECT_EQ(a >> 32, BigInt(1LL << 32));
    EXPECT_EQ(a >> 64, BigInt(1));
    EXPECT_EQ(a >> 65, BigInt(0));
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
