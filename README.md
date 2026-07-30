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
- **String I/O** -- decimal string parsing and output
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
explicit BigInt(const std::string& str) // Decimal string (optional leading '+' or '-')
BigInt(const BigInt& other)       // Copy
BigInt(BigInt&& other)            // Move
```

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
being truncated into a different shift.

### String Conversion

```cpp
std::string to_string() const;
std::string get_str() const;     // Alias for to_string()
std::string to_hex_upper() const;

std::ostream& operator<<(std::ostream& os, const BigInt& v);
std::istream& operator>>(std::istream& is, BigInt& v);
```

Both stream operators are decimal-only and ignore the numeric formatting
state of the stream (`std::hex`, `std::oct`, `std::showbase`,
`std::showpos`, `std::uppercase`). Use `to_hex_upper()` when hexadecimal
output is needed.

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

void swap(BigInt& other) noexcept;
BigInt abs(const BigInt& v);
void swap(BigInt& a, BigInt& b) noexcept;
```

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
| Bitwise operations | Temporarily converted to two's complement |

## License

[MIT License](LICENSE)
