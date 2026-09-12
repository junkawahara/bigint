# BigInt

[Japanese README](README_ja.md)

A header-only, arbitrary-precision integer library for C++11.

BigInt provides a lightweight alternative to GMP for projects that need
large integer arithmetic without external dependencies.

## Features

- **Header-only** -- just include `bigint/bigint.hpp`
- **C++11 compatible** -- no C++14 or later features required
- **No external dependencies** -- uses only the C++ standard library
- **Sign-magnitude representation** with little-endian 32-bit limbs
- **Arbitrary precision** -- limited only by available memory
- **Operator support** -- addition, subtraction, multiplication, comparison, bitwise, and shift operators (division and modulo are not provided)
- **Correct negative semantics** -- bitwise operations use two's complement interpretation; right shift is arithmetic (rounds toward -infinity)
- **String I/O** -- parsing and output in any base from 2 to 36, decimal by default
- **GMP-style conversions** -- `get_str()`, `get_ui()`, `get_si()`, `get_d()`, `get_d_2exp()`, `fits_*_p()` follow `mpz_class`, so code written for GMP ports with few changes
- **Hashable** -- `std::hash` is specialized, so BigInt can key `std::unordered_map` and `std::unordered_set`
- **Random number generation** -- uniform random BigInt via rejection sampling

## Quick Start

```cpp
#include <bigint/bigint.hpp>
#include <iostream>

int main() {
    using bigint::BigInt;

    BigInt a("123456789012345678901234567890");
    BigInt b("987654321098765432109876543210");

    std::cout << "a + b = " << a + b << std::endl;
    std::cout << "a * b = " << a * b << std::endl;

    // Compute 100!
    BigInt fact(1);
    for (int i = 2; i <= 100; ++i) {
        fact *= BigInt(i);
    }
    std::cout << "100! = " << fact << std::endl;

    return 0;
}
```

## Installation

### Option 1: Copy the header

Copy `include/bigint/bigint.hpp` into your project and add the include
path. The header carries the MIT copyright and permission notice, so it
satisfies the license conditions on its own; copying `LICENSE` next to it is
still recommended.

### Option 2: CMake with `add_subdirectory`

```cmake
add_subdirectory(path/to/bigint)
target_link_libraries(your_target PRIVATE bigint)
```

### Option 3: CMake with `FetchContent`

```cmake
include(FetchContent)
FetchContent_Declare(
    bigint
    GIT_REPOSITORY https://github.com/junkawahara/bigint.git
    GIT_TAG main  # see the note below
)
FetchContent_MakeAvailable(bigint)
target_link_libraries(your_target PRIVATE bigint)
```

`main` moves, so a given commit of your project would not always build
against the same BigInt. Pin `GIT_TAG` to a commit hash (or to a release
tag) for reproducible builds.

### Option 4: Installed package with `find_package`

`cmake --install` puts the header, a `bigintConfig.cmake` and a version
file under the install prefix:

```bash
cmake -S . -B build -DBIGINT_BUILD_TESTS=OFF
cmake --install build --prefix /path/to/prefix
```

A separate project then finds the installed package -- pass
`-DCMAKE_PREFIX_PATH=/path/to/prefix` to its `cmake` if the prefix is not a
standard one -- and links against the `bigint::bigint` target:

```cmake
find_package(bigint 0.1 REQUIRED)
target_link_libraries(your_target PRIVATE bigint::bigint)
```

The header defines `BIGINT_VERSION_MAJOR`, `BIGINT_VERSION_MINOR` and
`BIGINT_VERSION_PATCH`, which is also where the CMake package takes its
version from.

## API Reference

All types are in the `bigint` namespace.

### Constructors

```cpp
BigInt()                          // Zero
BigInt(int value)
BigInt(unsigned int value)
BigInt(long value)
BigInt(unsigned long value)
BigInt(long long value)
BigInt(unsigned long long value)
explicit BigInt(const std::string& str, int base = 10) // Digits in the given base
explicit BigInt(const char* str, int base = 10)        // The same for a C string
BigInt(const BigInt& other)       // Copy
BigInt(BigInt&& other)            // Move
```

The string constructors accept an optional leading `+` or `-` followed by
one or more digits of the given base, from 2 to 36, with the letters `a`
to `z` (in either case) standing for the digit values 10 to 35. Whitespace,
digit separators and base prefixes such as `0x` are rejected with
`std::invalid_argument`, as are an empty string, a base outside 2..36 and a
null `const char*`.

### Arithmetic Operators

```cpp
BigInt operator+(const BigInt& a, const BigInt& b);
BigInt operator-(const BigInt& a, const BigInt& b);
BigInt operator*(const BigInt& a, const BigInt& b);
BigInt operator+() const;     // Unary plus
BigInt operator-() const;     // Unary minus

BigInt& operator+=(const BigInt& rhs);
BigInt& operator-=(const BigInt& rhs);
BigInt& operator*=(const BigInt& rhs);
```

> **Note:** Division and modulo operators are not provided in the public API.

### Comparison Operators

```cpp
bool operator==(const BigInt& a, const BigInt& b);
bool operator!=(const BigInt& a, const BigInt& b);
bool operator< (const BigInt& a, const BigInt& b);
bool operator> (const BigInt& a, const BigInt& b);
bool operator<=(const BigInt& a, const BigInt& b);
bool operator>=(const BigInt& a, const BigInt& b);
```

### Bitwise Operators

Bitwise operations interpret values in two's complement.

```cpp
BigInt operator~() const;
BigInt operator&(const BigInt& a, const BigInt& b);
BigInt operator|(const BigInt& a, const BigInt& b);
BigInt operator^(const BigInt& a, const BigInt& b);

BigInt& operator&=(const BigInt& rhs);
BigInt& operator|=(const BigInt& rhs);
BigInt& operator^=(const BigInt& rhs);
```

### Shift Operators

Right shift on negative values is arithmetic (rounds toward -infinity).

```cpp
BigInt operator<<(const BigInt& a, std::size_t n);
BigInt operator>>(const BigInt& a, std::size_t n);

BigInt& operator<<=(std::size_t n);
BigInt& operator>>=(std::size_t n);
```

A shift count may also be given as any other integer type or as an unscoped
enumeration. A negative count throws `std::invalid_argument`, and a count
that `std::size_t` cannot represent throws `std::out_of_range` rather than
being truncated into a different shift. A count of any other type -- a
floating-point value in particular -- is rejected at compile time, so a
count can never be truncated, or converted through undefined behaviour,
before it is checked.

### String Conversion

```cpp
std::string get_str(int base = 10) const; // Digits in the given base
std::string to_string() const;            // Same as get_str(10)
std::string to_hex_upper() const;         // Same as get_str(-16)

std::ostream& operator<<(std::ostream& os, const BigInt& v);
std::istream& operator>>(std::istream& is, BigInt& v);
```

`get_str()` follows `mpz_get_str()`: a base from 2 to 36 uses the lowercase
letters `a` to `z` for the digit values 10 to 35, a base from -2 to -36 the
uppercase letters. A negative value gets a leading `-`; there is no base
prefix and no padding, and zero is `"0"` in every base. Any other base
throws `std::invalid_argument`. Both conversions are linear for a power-of-two
base and quadratic in the number of limbs otherwise.

Both stream operators are decimal-only and ignore the numeric formatting
state of the stream (`std::hex`, `std::oct`, `std::showbase`,
`std::showpos`, `std::uppercase`). Use `to_hex_upper()` when hexadecimal
output is needed.

Because the value is inserted as a string, `std::internal` pads before
the sign (`     -42`) rather than between the sign and the digits, as it
would for a built-in integer (`-     42`); `std::left`, `std::right`,
`std::setw` and `std::setfill` behave as for any string.

`operator>>` follows the built-in integer extractors: it skips leading
whitespace, consumes an optional `+`/`-` followed by the longest run of
decimal digits, and leaves the first character that cannot belong to the
number in the stream. If no digit is found, `failbit` is set and the target
is set to zero; if the stream has nothing left to extract at all, the target
keeps its previous value.

### Utility Functions

```cpp
int sign() const;                 // Returns -1, 0, or 1
bool is_zero() const;
explicit operator bool() const;   // true if non-zero

std::size_t bit_length() const;   // Bits in the magnitude; 0 for zero

void swap(BigInt& other) noexcept;
BigInt abs(const BigInt& v);
int sgn(const BigInt& v);                    // Same as v.sign()
int cmp(const BigInt& a, const BigInt& b);   // -1, 0, or 1
void swap(BigInt& a, BigInt& b) noexcept;
```

### Conversion to Built-in Types

These follow the `mpz_class` members of the same names.

```cpp
bool fits_ulong_p() const;   bool fits_slong_p() const;
bool fits_uint_p() const;    bool fits_sint_p() const;
bool fits_ushort_p() const;  bool fits_sshort_p() const;

unsigned long get_ui() const;    // Low bits of the magnitude; sign ignored
long get_si() const;             // The value when it fits in long
double get_d() const;            // Truncated toward zero; +/-inf if too large
double get_d_2exp(long* exp) const; // d with 0.5 <= |d| < 1, value = d * 2^exp
```

`get_ui()` and `get_si()` return the whole value when it fits and, like
`mpz_get_ui()` and `mpz_get_si()`, only the low bits otherwise; check the
matching `fits_*_p()` first when that matters. `get_d()` keeps the 53 most
significant bits and drops the rest (truncation toward zero, as
`mpz_get_d()` does), and returns an infinity when the magnitude is beyond
the range of `double`. `get_d_2exp()` never overflows, which makes it the
way to take the ratio of two values of any size as a `double` -- BigInt has
no division:

```cpp
long ea, eb;
double da = a.get_d_2exp(&ea);
double db = b.get_d_2exp(&eb);
double ratio = std::ldexp(da / db, static_cast<int>(ea - eb));
```

### Hashing

`std::hash<bigint::BigInt>` is specialized and consistent with `operator==`,
so `BigInt` can key `std::unordered_map` and `std::unordered_set`. The hash
value is not stable across library versions or platforms.

### Random Number Generation

```cpp
template<typename RNG>
BigInt uniform_random(const BigInt& upper, RNG& rng);
// Returns a uniformly distributed random BigInt in [0, upper).
// Throws std::invalid_argument if upper is not positive.
```

Example:

```cpp
using bigint::BigInt;

std::mt19937 rng(42);
BigInt r = bigint::uniform_random(BigInt("1000000000000000000000"), rng);
```

## Building and Testing

```bash
mkdir build && cd build
cmake ..
make -j4
./tests/bigint_tests
```

Tests use [Google Test](https://github.com/google/googletest) (v1.12.1),
which is automatically downloaded via CMake `FetchContent`, pinned to the
commit of the `release-1.12.1` tag. If the enclosing project already defines
a GoogleTest target (`GTest::gtest_main` or `gtest_main`), that one is
reused instead of fetching a second copy.

`BIGINT_STRICT_WARNINGS=ON` compiles the tests (and so the header) with
`-Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Wshadow -Werror`
(`/W4 /WX` on MSVC). The GitHub Actions workflow in `.github/workflows`
builds and runs the tests that way with GCC and Clang, with
AddressSanitizer and UndefinedBehaviorSanitizer, as a 32-bit build, and
with MSVC.

Tests are built by default only when bigint is the top-level project; set
`BIGINT_BUILD_TESTS=ON` to build them from a parent project. In that case
the parent must also call `enable_testing()` (or `include(CTest)`) at its
own top level, otherwise `ctest` run from the parent build directory finds
no tests -- CMake only registers tests with the directory tree in which
testing was enabled.

## Implementation Notes

| Property | Details |
|---|---|
| Representation | Sign-magnitude |
| Limb type | `std::uint32_t` |
| Limb order | Little-endian (least significant first) |
| Addition / Subtraction | O(n) |
| Multiplication | O(n * m), schoolbook algorithm |
| String parsing | Processes 9 decimal digits at a time (base 10^9) |
| String conversion | Base 10^9 chunks for decimal, base^k chunks otherwise; bit groups for power-of-two bases |
| Bitwise operations | Temporarily converted to two's complement |

## License

[MIT License](LICENSE)
