// BigInt -- a header-only arbitrary-precision integer library for C++11.
//
// MIT License
//
// Copyright (c) 2026 Jun Kawahara
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in all
// copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
// SOFTWARE.

#ifndef BIGINT_BIGINT_HPP
#define BIGINT_BIGINT_HPP

// The library version. CMakeLists.txt reads these three lines, so keep
// their exact form.
#define BIGINT_VERSION_MAJOR 0
#define BIGINT_VERSION_MINOR 1
#define BIGINT_VERSION_PATCH 0

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <ios>
#include <istream>
#include <limits>
#include <ostream>
#include <random>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace bigint {

namespace detail {

// Shift counts are std::size_t internally. Every other integer type, and
// every unscoped enumeration (which converts to std::size_t on its own and
// would otherwise wrap into a huge count), goes through to_shift_count()
// instead of relying on the implicit conversion: a negative count and a
// count too large for std::size_t both have to be rejected rather than
// silently turned into a different shift. Scoped enumerations have no such
// conversion and stay ill-formed.
template<typename T>
struct needs_shift_conversion
    : std::integral_constant<bool,
          (std::is_integral<T>::value &&
           !std::is_same<T, std::size_t>::value) ||
          (std::is_enum<T>::value &&
           std::is_convertible<T, std::size_t>::value)> {};

// Every remaining type -- floating-point types above all -- is rejected
// at compile time through deleted overloads. A double would otherwise
// reach the std::size_t overload by implicit conversion, silently
// truncating the count or, for a negative or huge value, invoking
// undefined behaviour before any check could run.
template<typename T>
struct is_rejected_shift_count
    : std::integral_constant<bool,
          !std::is_integral<T>::value && !std::is_enum<T>::value> {};

// The range check is made in whichever of the two unsigned types is wider,
// so that a count wider than std::size_t is rejected instead of being
// truncated into a different shift.
template<typename U>
std::size_t check_shift_count(U shift) {
    typedef typename std::conditional<
        (sizeof(U) > sizeof(std::size_t)), U, std::size_t>::type Wide;
    if (static_cast<Wide>(shift) >
        static_cast<Wide>(std::numeric_limits<std::size_t>::max())) {
        throw std::out_of_range("BigInt: shift count too large");
    }
    return static_cast<std::size_t>(shift);
}

template<typename T>
typename std::enable_if<
    std::is_integral<T>::value && std::is_signed<T>::value,
    std::size_t>::type
to_shift_count(T shift, const char* message) {
    if (shift < 0) {
        throw std::invalid_argument(message);
    }
    // Non-negative, so the conversion to the unsigned counterpart keeps the
    // value and check_shift_count() sees the full range of the type.
    return check_shift_count(
        static_cast<typename std::make_unsigned<T>::type>(shift));
}

template<typename T>
typename std::enable_if<
    std::is_integral<T>::value && std::is_unsigned<T>::value,
    std::size_t>::type
to_shift_count(T shift, const char*) {
    return check_shift_count(shift);
}

// Enumerations are checked through their underlying type, so a negative
// enumerator hits the signed overload above.
template<typename T>
typename std::enable_if<std::is_enum<T>::value, std::size_t>::type
to_shift_count(T shift, const char* message) {
    return to_shift_count(
        static_cast<typename std::underlying_type<T>::type>(shift), message);
}

} // namespace detail

class BigInt {
public:
    // ---------------------------------------------------------------
    // Constructors
    // ---------------------------------------------------------------
    BigInt() noexcept : limbs_(), negative_(false) {}

    // The built-in integer types have standard-mandated minimum widths but
    // no maximum, so every constructor below extracts limbs until the value
    // is exhausted instead of assuming 32 or 64 bits.
    BigInt(int value) : limbs_(), negative_(false) { init_signed(value); }
    BigInt(unsigned int value) : limbs_(), negative_(false) {
        init_unsigned(value);
    }

    BigInt(long value) : limbs_(), negative_(false) { init_signed(value); }
    BigInt(unsigned long value) : limbs_(), negative_(false) {
        init_unsigned(value);
    }

    BigInt(long long value) : limbs_(), negative_(false) {
        init_signed(value);
    }
    BigInt(unsigned long long value) : limbs_(), negative_(false) {
        init_unsigned(value);
    }

    // Parses str as an integer written in the given base, from 2 to 36: an
    // optional '+' or '-' followed by one or more digits, where the letters
    // a-z (in either case) stand for the digit values 10 to 35. Whitespace,
    // digit separators and base prefixes such as "0x" are not accepted.
    // Throws std::invalid_argument for an empty or malformed string and
    // for a base outside 2..36.
    explicit BigInt(const std::string& str, int base = 10)
        : limbs_(), negative_(false) {
        parse(str.data(), str.size(), base);
    }

    // The same for a C string. A null pointer throws std::invalid_argument
    // instead of being undefined behaviour.
    explicit BigInt(const char* str, int base = 10)
        : limbs_(), negative_(false) {
        if (str == nullptr) {
            throw std::invalid_argument("BigInt: null string");
        }
        parse(str, std::char_traits<char>::length(str), base);
    }

    BigInt(const BigInt& other) = default;
    BigInt(BigInt&& other) noexcept
        : limbs_(std::move(other.limbs_)), negative_(other.negative_) {
        other.negative_ = false;
    }

    // ---------------------------------------------------------------
    // Assignment
    // ---------------------------------------------------------------
    BigInt& operator=(const BigInt&) = default;
    BigInt& operator=(BigInt&& other) noexcept {
        if (this != &other) {
            limbs_ = std::move(other.limbs_);
            negative_ = other.negative_;
            other.negative_ = false;
        }
        return *this;
    }

    // ---------------------------------------------------------------
    // Unary operators
    // ---------------------------------------------------------------
    BigInt operator+() const { return *this; }
    BigInt operator-() const {
        BigInt result(*this);
        if (!result.is_zero()) {
            result.negative_ = !result.negative_;
        }
        return result;
    }

    // ---------------------------------------------------------------
    // Arithmetic: += -= *=
    // ---------------------------------------------------------------
    BigInt& operator+=(const BigInt& rhs) {
        if (negative_ == rhs.negative_) {
            // Same sign: add magnitudes
            BigInt sum = add_abs(*this, rhs);
            limbs_ = std::move(sum.limbs_);
            // keep negative_ unchanged
        } else {
            // Different signs: subtract magnitudes
            int cmp = compare_abs(*this, rhs);
            if (cmp == 0) {
                limbs_.clear();
                negative_ = false;
            } else if (cmp > 0) {
                BigInt diff = sub_abs(*this, rhs);
                limbs_ = std::move(diff.limbs_);
                // keep negative_ unchanged
            } else {
                BigInt diff = sub_abs(rhs, *this);
                limbs_ = std::move(diff.limbs_);
                negative_ = rhs.negative_;
            }
        }
        normalize();
        return *this;
    }

    BigInt& operator-=(const BigInt& rhs) {
        if (negative_ != rhs.negative_) {
            // Different signs: add magnitudes
            BigInt sum = add_abs(*this, rhs);
            limbs_ = std::move(sum.limbs_);
            // keep negative_ unchanged
        } else {
            // Same sign: subtract magnitudes
            int cmp = compare_abs(*this, rhs);
            if (cmp == 0) {
                limbs_.clear();
                negative_ = false;
            } else if (cmp > 0) {
                BigInt diff = sub_abs(*this, rhs);
                limbs_ = std::move(diff.limbs_);
                // keep negative_ unchanged
            } else {
                BigInt diff = sub_abs(rhs, *this);
                limbs_ = std::move(diff.limbs_);
                negative_ = !negative_;
            }
        }
        normalize();
        return *this;
    }

    BigInt& operator*=(const BigInt& rhs) {
        if (is_zero() || rhs.is_zero()) {
            limbs_.clear();
            negative_ = false;
            return *this;
        }
        bool result_neg = (negative_ != rhs.negative_);
        BigInt product = mul_abs(*this, rhs);
        limbs_ = std::move(product.limbs_);
        negative_ = result_neg;
        normalize();
        return *this;
    }

    // ---------------------------------------------------------------
    // Arithmetic: binary operators
    // ---------------------------------------------------------------
    friend BigInt operator+(const BigInt& a, const BigInt& b) {
        BigInt result(a);
        result += b;
        return result;
    }

    friend BigInt operator-(const BigInt& a, const BigInt& b) {
        BigInt result(a);
        result -= b;
        return result;
    }

    friend BigInt operator*(const BigInt& a, const BigInt& b) {
        if (a.is_zero() || b.is_zero()) return BigInt();
        BigInt result = mul_abs(a, b);
        result.negative_ = (a.negative_ != b.negative_);
        result.normalize();
        return result;
    }

    // ---------------------------------------------------------------
    // Comparison
    // ---------------------------------------------------------------
    friend bool operator==(const BigInt& a, const BigInt& b) {
        if (a.negative_ != b.negative_) return false;
        return a.limbs_ == b.limbs_;
    }

    friend bool operator!=(const BigInt& a, const BigInt& b) {
        return !(a == b);
    }

    friend bool operator<(const BigInt& a, const BigInt& b) {
        if (a.negative_ != b.negative_) {
            return a.negative_;
        }
        int cmp = compare_abs(a, b);
        return a.negative_ ? (cmp > 0) : (cmp < 0);
    }

    friend bool operator>(const BigInt& a, const BigInt& b) {
        return b < a;
    }

    friend bool operator<=(const BigInt& a, const BigInt& b) {
        return !(b < a);
    }

    friend bool operator>=(const BigInt& a, const BigInt& b) {
        return !(a < b);
    }

    // ---------------------------------------------------------------
    // Bit shift: <<= >>=
    // ---------------------------------------------------------------
    BigInt& operator<<=(std::size_t shift) {
        if (is_zero() || shift == 0) return *this;

        std::size_t limb_shift = shift / 32;
        std::size_t bit_shift = shift % 32;

        if (bit_shift == 0) {
            limbs_.insert(limbs_.begin(), limb_shift, 0);
        } else {
            std::size_t old_size = limbs_.size();
            limbs_.resize(old_size + limb_shift + 1, 0);

            // Shift bits within limbs (from high to low to avoid overlap)
            for (std::size_t i = old_size; i > 0; --i) {
                limbs_[i - 1 + limb_shift + 1] |=
                    limbs_[i - 1] >> (32 - bit_shift);
                limbs_[i - 1 + limb_shift] =
                    limbs_[i - 1] << bit_shift;
            }
            // Clear the low limbs
            for (std::size_t i = 0; i < limb_shift; ++i) {
                limbs_[i] = 0;
            }
        }
        normalize();
        return *this;
    }

    template<typename Shift>
    typename std::enable_if<
        detail::needs_shift_conversion<Shift>::value, BigInt&>::type
    operator<<=(Shift shift) {
        return *this <<= detail::to_shift_count(
            shift, "BigInt: negative left shift");
    }

    template<typename Shift>
    typename std::enable_if<
        detail::is_rejected_shift_count<Shift>::value, BigInt&>::type
    operator<<=(Shift) = delete;

    BigInt& operator>>=(std::size_t shift) {
        if (is_zero() || shift == 0) return *this;

        std::size_t limb_shift = shift / 32;
        std::size_t bit_shift = shift % 32;

        // For negative numbers: arithmetic right shift (round toward -inf)
        // We need to check if any shifted-out bits are non-zero
        bool round_down = false;
        if (negative_) {
            // Check if any of the shifted-out bits are set
            for (std::size_t i = 0; i < limb_shift && i < limbs_.size(); ++i) {
                if (limbs_[i] != 0) {
                    round_down = true;
                    break;
                }
            }
            if (!round_down && bit_shift > 0 && limb_shift < limbs_.size()) {
                std::uint32_t mask = (1U << bit_shift) - 1U;
                if (limbs_[limb_shift] & mask) {
                    round_down = true;
                }
            }
        }

        if (limb_shift >= limbs_.size()) {
            limbs_.clear();
            negative_ = false;
            if (round_down) {
                // Result is -1
                limbs_.push_back(1);
                negative_ = true;
            }
            return *this;
        }

        if (bit_shift == 0) {
            limbs_.erase(limbs_.begin(),
                         limbs_.begin() +
                             static_cast<std::ptrdiff_t>(limb_shift));
        } else {
            std::size_t new_size = limbs_.size() - limb_shift;
            for (std::size_t i = 0; i < new_size; ++i) {
                limbs_[i] = limbs_[i + limb_shift] >> bit_shift;
                if (i + limb_shift + 1 < limbs_.size()) {
                    limbs_[i] |=
                        limbs_[i + limb_shift + 1] << (32 - bit_shift);
                }
            }
            limbs_.resize(new_size);
        }
        normalize();

        if (round_down) {
            // Add 1 to magnitude for negative numbers
            // If magnitude became zero after shift, we need to restore negative flag
            if (is_zero()) {
                limbs_.push_back(1);
                negative_ = true;
            } else {
                add_one_to_magnitude();
            }
            normalize();
        }

        return *this;
    }

    template<typename Shift>
    typename std::enable_if<
        detail::needs_shift_conversion<Shift>::value, BigInt&>::type
    operator>>=(Shift shift) {
        return *this >>= detail::to_shift_count(
            shift, "BigInt: negative right shift");
    }

    template<typename Shift>
    typename std::enable_if<
        detail::is_rejected_shift_count<Shift>::value, BigInt&>::type
    operator>>=(Shift) = delete;

    friend BigInt operator<<(const BigInt& a, std::size_t shift) {
        BigInt result(a);
        result <<= shift;
        return result;
    }

    template<typename Shift>
    friend typename std::enable_if<
        detail::needs_shift_conversion<Shift>::value, BigInt>::type
    operator<<(const BigInt& a, Shift shift) {
        BigInt result(a);
        result <<= shift;
        return result;
    }

    template<typename Shift>
    friend typename std::enable_if<
        detail::is_rejected_shift_count<Shift>::value, BigInt>::type
    operator<<(const BigInt&, Shift) = delete;

    friend BigInt operator>>(const BigInt& a, std::size_t shift) {
        BigInt result(a);
        result >>= shift;
        return result;
    }

    template<typename Shift>
    friend typename std::enable_if<
        detail::needs_shift_conversion<Shift>::value, BigInt>::type
    operator>>(const BigInt& a, Shift shift) {
        BigInt result(a);
        result >>= shift;
        return result;
    }

    template<typename Shift>
    friend typename std::enable_if<
        detail::is_rejected_shift_count<Shift>::value, BigInt>::type
    operator>>(const BigInt&, Shift) = delete;

    // ---------------------------------------------------------------
    // Bitwise: ~ & | ^
    // ---------------------------------------------------------------

    // ~x = -(x + 1) for two's complement semantics
    BigInt operator~() const {
        if (negative_) {
            // ~(-x) = x - 1
            BigInt result(*this);
            result.negative_ = false;
            result.sub_one_from_magnitude();
            result.normalize();
            return result;
        } else {
            // ~x = -(x + 1)
            BigInt result(*this);
            result.add_one_to_magnitude();
            result.negative_ = true;
            result.normalize();
            return result;
        }
    }

    BigInt& operator&=(const BigInt& rhs) {
        *this = *this & rhs;
        return *this;
    }

    BigInt& operator|=(const BigInt& rhs) {
        *this = *this | rhs;
        return *this;
    }

    BigInt& operator^=(const BigInt& rhs) {
        *this = *this ^ rhs;
        return *this;
    }

    friend BigInt operator&(const BigInt& a, const BigInt& b) {
        return bitwise_op(a, b, BitOp::AND);
    }

    friend BigInt operator|(const BigInt& a, const BigInt& b) {
        return bitwise_op(a, b, BitOp::OR);
    }

    friend BigInt operator^(const BigInt& a, const BigInt& b) {
        return bitwise_op(a, b, BitOp::XOR);
    }

    // ---------------------------------------------------------------
    // String conversion
    // ---------------------------------------------------------------
    // Returns the value written in the given base, as mpz_get_str() does:
    // a base from 2 to 36 uses the lowercase letters a-z for the digit
    // values 10 to 35, a base from -2 to -36 the uppercase letters. A
    // negative value gets a leading '-'; there is no base prefix and no
    // padding, and zero is "0" in every base. Throws std::invalid_argument
    // for any other base.
    std::string get_str(int base = 10) const {
        const bool upper = base < 0;
        const int b = upper ? -base : base;
        if (b < 2 || b > 36) {
            throw std::invalid_argument(
                "BigInt: base must be between 2 and 36, or -2 and -36");
        }
        const char* const digit_chars = upper
            ? "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ"
            : "0123456789abcdefghijklmnopqrstuvwxyz";
        if (is_zero()) return "0";

        // Digits are produced least significant first and reversed at the
        // end, so that the string grows at its back.
        std::string result;
        const std::size_t total_bits = bit_length();

        if ((b & (b - 1)) == 0) {
            // A power-of-two base maps to fixed-width bit groups, which
            // can be read straight off the limbs in linear time.
            std::size_t bits_per_digit = 0;
            for (int t = b; t > 1; t >>= 1) ++bits_per_digit;
            for (std::size_t pos = 0; pos < total_bits; pos += bits_per_digit) {
                result += digit_chars[bits_from(pos, bits_per_digit)];
            }
        } else {
            // Otherwise peel off the largest power of the base that fits
            // in a limb at a time; every chunk but the most significant
            // one is padded to the full width.
            std::uint32_t chunk_base;
            std::size_t chunk_digits;
            chunk_parameters(b, chunk_base, chunk_digits);
            const std::uint32_t ub = static_cast<std::uint32_t>(b);

            BigInt magnitude(*this);
            magnitude.negative_ = false;
            while (!magnitude.is_zero()) {
                // Base 10 is by far the most common one. Spelling its
                // chunk base out as a literal lets the compiler replace
                // the division inside divmod_single() by a multiplication
                // once the call is inlined, which roughly halves the time
                // of the whole conversion.
                std::uint32_t chunk = (b == 10)
                    ? magnitude.divmod_single(1000000000U)
                    : magnitude.divmod_single(chunk_base);
                std::size_t emitted = 0;
                do {
                    result += digit_chars[chunk % ub];
                    chunk /= ub;
                    ++emitted;
                } while (chunk != 0);
                if (!magnitude.is_zero()) {
                    result.append(chunk_digits - emitted, '0');
                }
            }
        }

        if (negative_) result += '-';
        std::reverse(result.begin(), result.end());
        return result;
    }

    std::string to_string() const { return get_str(10); }

    std::string to_hex_upper() const { return get_str(-16); }

    // ---------------------------------------------------------------
    // Stream I/O
    // ---------------------------------------------------------------
    // Both stream operators are decimal-only: they ignore the numeric
    // formatting state of the stream (basefield, showpos, uppercase,
    // showbase). Use to_hex_upper() when a hexadecimal representation is
    // needed. Padding (width, fill, adjustfield) is applied by the
    // std::string insertion below, as it is for any other string output.
    friend std::ostream& operator<<(std::ostream& os, const BigInt& val) {
        return os << val.to_string();
    }

    // Extraction follows the built-in integer extractors: leading whitespace
    // is skipped, the longest decimal prefix is consumed and the first
    // character that cannot belong to it is left in the stream. If no digit
    // is found, failbit is set and val is zeroed, which is what num_get does
    // for the built-in types; if the sentry already fails (end of input, for
    // instance) nothing is extracted and val keeps its previous value.
    friend std::istream& operator>>(std::istream& is, BigInt& val) {
        std::istream::sentry sentry(is);
        if (!sentry) {
            return is;
        }

        typedef std::istream::traits_type traits;
        const std::istream::int_type eof = traits::eof();

        std::string s;
        std::istream::int_type c = is.peek();
        if (c != eof && (c == '+' || c == '-')) {
            s += traits::to_char_type(c);
            is.get();
            c = is.peek();
        }

        bool has_digit = false;
        while (c != eof && c >= '0' && c <= '9') {
            s += traits::to_char_type(c);
            has_digit = true;
            is.get();
            c = is.peek();
        }

        if (!has_digit) {
            val = BigInt();
            is.setstate(std::ios::failbit);
            return is;
        }

        val = BigInt(s);
        return is;
    }

    // ---------------------------------------------------------------
    // Utility
    // ---------------------------------------------------------------
    friend BigInt abs(const BigInt& x);

    int sign() const {
        if (is_zero()) return 0;
        return negative_ ? -1 : 1;
    }

    bool is_zero() const {
        return limbs_.empty();
    }

    void swap(BigInt& other) noexcept {
        limbs_.swap(other.limbs_);
        std::swap(negative_, other.negative_);
    }

    explicit operator bool() const {
        return !is_zero();
    }

    // Number of bits in the magnitude: 0 for zero, 1 for +/-1, 33 for
    // +/-2^32 and so on. (mpz_sizeinbase(x, 2) is the same except that it
    // reports 1 for zero.)
    std::size_t bit_length() const {
        if (is_zero()) return 0;
        std::size_t bits = (limbs_.size() - 1) * 32;
        std::uint32_t top = limbs_.back();
        while (top > 0) {
            ++bits;
            top >>= 1;
        }
        return bits;
    }

    // ---------------------------------------------------------------
    // Conversion to the built-in types, after mpz_class
    // ---------------------------------------------------------------
    bool fits_ulong_p() const { return fits_unsigned<unsigned long>(); }
    bool fits_slong_p() const { return fits_signed<long>(); }
    bool fits_uint_p() const { return fits_unsigned<unsigned int>(); }
    bool fits_sint_p() const { return fits_signed<int>(); }
    bool fits_ushort_p() const { return fits_unsigned<unsigned short>(); }
    bool fits_sshort_p() const { return fits_signed<short>(); }

    // The low bits of the magnitude that fit in unsigned long; the sign is
    // ignored, as mpz_get_ui() does. Check fits_ulong_p() first when the
    // whole value is needed.
    unsigned long get_ui() const { return low_bits<unsigned long>(); }

    // The value when it fits in long. Otherwise the low bits of the value,
    // with its sign, computed exactly as mpz_get_si() does; check
    // fits_slong_p() first when that matters.
    long get_si() const {
        const unsigned long low = low_bits<unsigned long>();
        const unsigned long max =
            static_cast<unsigned long>(std::numeric_limits<long>::max());
        if (!negative_) {
            return static_cast<long>(low & max);
        }
        // Written this way so that the most negative long comes out right.
        return -1 - static_cast<long>((low - 1UL) & max);
    }

    // The value as a double, truncated toward zero when the magnitude has
    // more than 53 significant bits, as mpz_get_d() does; +/-infinity when
    // the magnitude is too large for a double.
    double get_d() const {
        long exponent = 0;
        const double d = get_d_2exp(&exponent);
        if (exponent > std::numeric_limits<int>::max()) {
            return negative_ ? -std::numeric_limits<double>::infinity()
                             : std::numeric_limits<double>::infinity();
        }
        return std::ldexp(d, static_cast<int>(exponent));
    }

    // Splits the value into d and exp with value = d * 2^exp, where
    // 0.5 <= |d| < 1 (d is 0 and exp is 0 for zero), truncating toward zero
    // beyond 53 significant bits, as mpz_get_d_2exp() does. Unlike get_d()
    // this never overflows, so it is the way to take the ratio of two
    // values of any size as a double:
    //     long ea, eb;
    //     double da = a.get_d_2exp(&ea), db = b.get_d_2exp(&eb);
    //     double ratio = std::ldexp(da / db, static_cast<int>(ea - eb));
    double get_d_2exp(long* exp) const {
        if (is_zero()) {
            *exp = 0;
            return 0.0;
        }
        const std::size_t bits = bit_length();
        // The 53 most significant bits, top bit set, as an exact integer.
        std::uint64_t top;
        if (bits < 53) {
            top = bits_from(0, bits) << (53 - bits);
        } else {
            top = bits_from(bits - 53, 53);
        }
        *exp = static_cast<long>(bits);
        const double d = std::ldexp(static_cast<double>(top), -53);
        return negative_ ? -d : d;
    }

private:
    friend struct std::hash<BigInt>;

    std::vector<std::uint32_t> limbs_; // little-endian
    bool negative_;                    // false for zero

    // ---------------------------------------------------------------
    // init_unsigned: build the magnitude from an unsigned value of any
    // width, 32 bits at a time. Shifting by the width of the type (or more)
    // is undefined, so a type that is no wider than one limb -- which the
    // first iteration has already consumed in full -- is cleared instead of
    // shifted. The shift amount stays 0 in that case, so no dead branch can
    // trip an over-wide shift either.
    // ---------------------------------------------------------------
    template<typename U>
    void init_unsigned(U value) {
        const bool wider_than_limb = std::numeric_limits<U>::digits > 32;
        const int step = wider_than_limb ? 32 : 0;
        while (value != 0) {
            limbs_.push_back(static_cast<std::uint32_t>(
                value & static_cast<U>(0xFFFFFFFFU)));
            value = wider_than_limb ? static_cast<U>(value >> step)
                                    : static_cast<U>(0);
        }
    }

    // ---------------------------------------------------------------
    // init_signed: store |value| without ever negating a signed value,
    // which would overflow for the most negative one.
    // ---------------------------------------------------------------
    template<typename S>
    void init_signed(S value) {
        typedef typename std::make_unsigned<S>::type U;
        U magnitude = static_cast<U>(value);
        if (value < 0) {
            negative_ = true;
            // Modular negation on the unsigned type is well-defined.
            magnitude = static_cast<U>(static_cast<U>(0) - magnitude);
        }
        init_unsigned(magnitude);
    }

    // ---------------------------------------------------------------
    // parse: the string constructors. The digits are validated before
    // anything is accumulated, then consumed in chunks of as many digits
    // as fit in one limb: value = value * base^k + chunk.
    // ---------------------------------------------------------------
    static int digit_value(char c) {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'z') return c - 'a' + 10;
        if (c >= 'A' && c <= 'Z') return c - 'A' + 10;
        return 36; // never a valid digit
    }

    void parse(const char* s, std::size_t n, int base) {
        if (base < 2 || base > 36) {
            throw std::invalid_argument("BigInt: base must be between 2 and 36");
        }
        if (n == 0) {
            throw std::invalid_argument("BigInt: empty string");
        }

        std::size_t pos = 0;
        bool neg = false;
        if (s[pos] == '-') {
            neg = true;
            ++pos;
        } else if (s[pos] == '+') {
            ++pos;
        }
        if (pos >= n) {
            throw std::invalid_argument("BigInt: no digits in string");
        }
        for (std::size_t i = pos; i < n; ++i) {
            if (digit_value(s[i]) >= base) {
                throw std::invalid_argument(
                    "BigInt: invalid character in string");
            }
        }
        while (pos < n && s[pos] == '0') {
            ++pos;
        }

        std::uint32_t chunk_base;
        std::size_t chunk_digits;
        chunk_parameters(base, chunk_base, chunk_digits);
        const std::uint32_t ub = static_cast<std::uint32_t>(base);

        const std::size_t len = n - pos;
        const char* digits = s + pos;
        for (std::size_t i = 0; i < len; ) {
            // The first chunk takes the digits left over, so that every
            // later one is full.
            std::size_t take = (len - i) % chunk_digits;
            if (take == 0) take = chunk_digits;

            std::uint32_t chunk = 0;
            std::uint32_t multiplier = 1;
            for (std::size_t j = 0; j < take; ++j) {
                chunk = chunk * ub +
                        static_cast<std::uint32_t>(digit_value(digits[i + j]));
                multiplier *= ub;
            }
            mul_single_add(multiplier, chunk);
            i += take;
        }

        negative_ = neg;
        normalize();
    }

    // The largest power of base that fits in a limb, and its exponent.
    static void chunk_parameters(int base, std::uint32_t& chunk_base,
                                 std::size_t& chunk_digits) {
        const std::uint32_t ub = static_cast<std::uint32_t>(base);
        chunk_base = ub;
        chunk_digits = 1;
        while (chunk_base <= 0xFFFFFFFFU / ub) {
            chunk_base *= ub;
            ++chunk_digits;
        }
    }

    // ---------------------------------------------------------------
    // bits_from: count bits (at most 64) of the magnitude starting at
    // bit position pos, least significant first; bits beyond the top of
    // the magnitude read as zero.
    // ---------------------------------------------------------------
    std::uint64_t bits_from(std::size_t pos, std::size_t count) const {
        std::uint64_t result = 0;
        std::size_t got = 0;
        while (got < count) {
            const std::size_t limb = (pos + got) / 32;
            const std::size_t offset = (pos + got) % 32;
            if (limb >= limbs_.size()) break;
            std::size_t take = 32 - offset;
            if (take > count - got) take = count - got;
            const std::uint64_t piece =
                (static_cast<std::uint64_t>(limbs_[limb]) >> offset) &
                ((static_cast<std::uint64_t>(1) << take) - 1);
            result |= piece << got;
            got += take;
        }
        return result;
    }

    // ---------------------------------------------------------------
    // low_bits: the magnitude truncated to an unsigned type of any width.
    // As in init_unsigned, no shift ever reaches the width of the type.
    // ---------------------------------------------------------------
    template<typename U>
    U low_bits() const {
        const std::size_t digits =
            static_cast<std::size_t>(std::numeric_limits<U>::digits);
        U value = 0;
        for (std::size_t i = 0; i < limbs_.size() && 32 * i < digits; ++i) {
            value = static_cast<U>(
                value | static_cast<U>(static_cast<U>(limbs_[i]) << (32 * i)));
        }
        return value;
    }

    template<typename U>
    bool fits_unsigned() const {
        return !negative_ &&
               bit_length() <=
                   static_cast<std::size_t>(std::numeric_limits<U>::digits);
    }

    // A signed type holds every magnitude below 2^digits, plus -2^digits
    // itself: the one negative value whose magnitude has digits + 1 bits
    // and is a power of two.
    template<typename S>
    bool fits_signed() const {
        const std::size_t digits =
            static_cast<std::size_t>(std::numeric_limits<S>::digits);
        const std::size_t bits = bit_length();
        if (bits <= digits) return true;
        return negative_ && bits == digits + 1 && is_power_of_two_magnitude();
    }

    bool is_power_of_two_magnitude() const {
        if (is_zero()) return false;
        for (std::size_t i = 0; i + 1 < limbs_.size(); ++i) {
            if (limbs_[i] != 0) return false;
        }
        const std::uint32_t top = limbs_.back();
        return (top & (top - 1)) == 0;
    }

    // Equal values have identical limbs and sign, so hashing both makes
    // the hash consistent with operator==. The value is not stable across
    // library versions or platforms.
    std::size_t hash_value() const {
        std::size_t h = negative_ ? static_cast<std::size_t>(0x5bd1e995U)
                                  : static_cast<std::size_t>(0);
        for (std::size_t i = 0; i < limbs_.size(); ++i) {
            h ^= static_cast<std::size_t>(limbs_[i]) +
                 static_cast<std::size_t>(0x9e3779b9U) + (h << 6) + (h >> 2);
        }
        return h;
    }

    // ---------------------------------------------------------------
    // normalize: remove trailing zero limbs, fix zero sign
    // ---------------------------------------------------------------
    void normalize() {
        while (!limbs_.empty() && limbs_.back() == 0) {
            limbs_.pop_back();
        }
        if (limbs_.empty()) {
            negative_ = false;
        }
    }

    // ---------------------------------------------------------------
    // compare_abs: compare absolute values, returns -1, 0, +1
    // ---------------------------------------------------------------
    static int compare_abs(const BigInt& a, const BigInt& b) {
        if (a.limbs_.size() != b.limbs_.size()) {
            return a.limbs_.size() < b.limbs_.size() ? -1 : 1;
        }
        for (std::size_t i = a.limbs_.size(); i > 0; --i) {
            if (a.limbs_[i - 1] != b.limbs_[i - 1]) {
                return a.limbs_[i - 1] < b.limbs_[i - 1] ? -1 : 1;
            }
        }
        return 0;
    }

    // ---------------------------------------------------------------
    // add_abs: add absolute values
    // ---------------------------------------------------------------
    static BigInt add_abs(const BigInt& a, const BigInt& b) {
        BigInt result;
        std::size_t max_size = std::max(a.limbs_.size(), b.limbs_.size());
        // The sum has at most one limb more than the longer operand.
        result.limbs_.resize(max_size + 1, 0);

        std::uint64_t carry = 0;
        for (std::size_t i = 0; i < max_size; ++i) {
            std::uint64_t sum = carry;
            if (i < a.limbs_.size()) sum += a.limbs_[i];
            if (i < b.limbs_.size()) sum += b.limbs_[i];
            result.limbs_[i] = static_cast<std::uint32_t>(sum & 0xFFFFFFFFULL);
            carry = sum >> 32;
        }
        result.limbs_[max_size] = static_cast<std::uint32_t>(carry);
        result.normalize();
        return result;
    }

    // ---------------------------------------------------------------
    // sub_abs: subtract absolute values, |a| >= |b| required
    // ---------------------------------------------------------------
    static BigInt sub_abs(const BigInt& a, const BigInt& b) {
        BigInt result;
        result.limbs_.resize(a.limbs_.size(), 0);

        std::int64_t borrow = 0;
        for (std::size_t i = 0; i < a.limbs_.size(); ++i) {
            std::int64_t diff =
                static_cast<std::int64_t>(a.limbs_[i]) - borrow;
            if (i < b.limbs_.size()) {
                diff -= static_cast<std::int64_t>(b.limbs_[i]);
            }
            if (diff < 0) {
                diff += static_cast<std::int64_t>(1ULL << 32);
                borrow = 1;
            } else {
                borrow = 0;
            }
            result.limbs_[i] = static_cast<std::uint32_t>(diff);
        }
        result.normalize();
        return result;
    }

    // ---------------------------------------------------------------
    // mul_abs: multiply absolute values (schoolbook O(n*m))
    // ---------------------------------------------------------------
    static BigInt mul_abs(const BigInt& a, const BigInt& b) {
        if (a.is_zero() || b.is_zero()) return BigInt();

        BigInt result;
        result.limbs_.resize(a.limbs_.size() + b.limbs_.size(), 0);

        for (std::size_t i = 0; i < a.limbs_.size(); ++i) {
            std::uint64_t carry = 0;
            for (std::size_t j = 0; j < b.limbs_.size(); ++j) {
                std::uint64_t prod =
                    static_cast<std::uint64_t>(a.limbs_[i]) *
                    static_cast<std::uint64_t>(b.limbs_[j]) +
                    result.limbs_[i + j] + carry;
                result.limbs_[i + j] =
                    static_cast<std::uint32_t>(prod & 0xFFFFFFFFULL);
                carry = prod >> 32;
            }
            // Propagate remaining carry
            for (std::size_t k = i + b.limbs_.size();
                 carry && k < result.limbs_.size(); ++k) {
                std::uint64_t sum =
                    static_cast<std::uint64_t>(result.limbs_[k]) + carry;
                result.limbs_[k] =
                    static_cast<std::uint32_t>(sum & 0xFFFFFFFFULL);
                carry = sum >> 32;
            }
        }
        result.normalize();
        return result;
    }

    // ---------------------------------------------------------------
    // divmod_single: divide by single std::uint32_t, return remainder
    // Used internally for to_string()
    // ---------------------------------------------------------------
    std::uint32_t divmod_single(std::uint32_t divisor) {
        std::uint64_t remainder = 0;
        for (std::size_t i = limbs_.size(); i > 0; --i) {
            std::uint64_t cur = (remainder << 32) | limbs_[i - 1];
            limbs_[i - 1] = static_cast<std::uint32_t>(cur / divisor);
            remainder = cur % divisor;
        }
        normalize();
        return static_cast<std::uint32_t>(remainder);
    }

    // ---------------------------------------------------------------
    // mul_single_add: this = this * multiplier + addend
    // Used internally for string constructor
    // ---------------------------------------------------------------
    void mul_single_add(std::uint32_t multiplier, std::uint32_t addend) {
        std::uint64_t carry = addend;
        for (std::size_t i = 0; i < limbs_.size(); ++i) {
            std::uint64_t prod =
                static_cast<std::uint64_t>(limbs_[i]) * multiplier + carry;
            limbs_[i] = static_cast<std::uint32_t>(prod & 0xFFFFFFFFULL);
            carry = prod >> 32;
        }
        if (carry) {
            limbs_.push_back(static_cast<std::uint32_t>(carry));
        }
    }

    // ---------------------------------------------------------------
    // add_one_to_magnitude: |this| += 1
    // ---------------------------------------------------------------
    void add_one_to_magnitude() {
        std::uint64_t carry = 1;
        for (std::size_t i = 0; i < limbs_.size() && carry; ++i) {
            std::uint64_t sum = static_cast<std::uint64_t>(limbs_[i]) + carry;
            limbs_[i] = static_cast<std::uint32_t>(sum & 0xFFFFFFFFULL);
            carry = sum >> 32;
        }
        if (carry) {
            limbs_.push_back(static_cast<std::uint32_t>(carry));
        }
    }

    // ---------------------------------------------------------------
    // sub_one_from_magnitude: |this| -= 1 (assumes not zero)
    // ---------------------------------------------------------------
    void sub_one_from_magnitude() {
        for (std::size_t i = 0; i < limbs_.size(); ++i) {
            if (limbs_[i] > 0) {
                --limbs_[i];
                return;
            }
            limbs_[i] = 0xFFFFFFFFU;
        }
    }

    // ---------------------------------------------------------------
    // Bitwise operation helper
    // ---------------------------------------------------------------
    enum class BitOp { AND, OR, XOR };

    // The two's complement form used by the bitwise operators: the low
    // limbs of an infinitely wide two's complement number, plus whether
    // every limb above them is all ones (a negative value) or all zeros.
    struct TwosComplement {
        std::vector<std::uint32_t> digits;
        bool infinite_ones;
    };

    static TwosComplement to_twos_complement(const BigInt& x) {
        TwosComplement tc;
        if (!x.negative_) {
            tc.digits = x.limbs_;
            tc.infinite_ones = false;
        } else {
            // A negative value -m is ~(m - 1) in two's complement.
            tc.digits = x.limbs_;
            // Subtract 1
            for (std::size_t i = 0; i < tc.digits.size(); ++i) {
                if (tc.digits[i] > 0) {
                    --tc.digits[i];
                    break;
                }
                tc.digits[i] = 0xFFFFFFFFU;
            }
            // Complement all digits
            for (std::size_t i = 0; i < tc.digits.size(); ++i) {
                tc.digits[i] = ~tc.digits[i];
            }
            // All-ones limbs at the top are the infinite ones and need
            // not be stored.
            while (!tc.digits.empty() && tc.digits.back() == 0xFFFFFFFFU) {
                tc.digits.pop_back();
            }
            tc.infinite_ones = true;
        }
        return tc;
    }

    static BigInt from_twos_complement(
        const std::vector<std::uint32_t>& digits, bool negative) {
        BigInt result;
        if (!negative) {
            result.limbs_ = digits;
            result.negative_ = false;
        } else {
            // The digits are the low limbs of ~(m - 1) for the magnitude
            // m, so m = ~digits + 1; the limbs above them are all ones
            // and complement to zero.
            result.limbs_ = digits;
            for (std::size_t i = 0; i < result.limbs_.size(); ++i) {
                result.limbs_[i] = ~result.limbs_[i];
            }
            result.add_one_to_magnitude();
            result.negative_ = true;
        }
        result.normalize();
        return result;
    }

    static BigInt bitwise_op(const BigInt& a, const BigInt& b, BitOp op) {
        TwosComplement ta = to_twos_complement(a);
        TwosComplement tb = to_twos_complement(b);

        bool result_negative = false;
        switch (op) {
            case BitOp::AND:
                result_negative =
                    ta.infinite_ones && tb.infinite_ones;
                break;
            case BitOp::OR:
                result_negative =
                    ta.infinite_ones || tb.infinite_ones;
                break;
            case BitOp::XOR:
                result_negative =
                    ta.infinite_ones != tb.infinite_ones;
                break;
        }

        // Beyond the stored digits every limb of the result is the
        // combination of the two infinite parts, which from_twos_complement()
        // reconstructs from result_negative alone (an empty digit vector
        // with result_negative set is -1).
        std::size_t max_size =
            std::max(ta.digits.size(), tb.digits.size());

        std::vector<std::uint32_t> result_digits(max_size);

        for (std::size_t i = 0; i < max_size; ++i) {
            std::uint32_t da = (i < ta.digits.size()) ? ta.digits[i] :
                          (ta.infinite_ones ? 0xFFFFFFFFU : 0U);
            std::uint32_t db = (i < tb.digits.size()) ? tb.digits[i] :
                          (tb.infinite_ones ? 0xFFFFFFFFU : 0U);

            switch (op) {
                case BitOp::AND: result_digits[i] = da & db; break;
                case BitOp::OR:  result_digits[i] = da | db; break;
                case BitOp::XOR: result_digits[i] = da ^ db; break;
            }
        }

        return from_twos_complement(result_digits, result_negative);
    }

    // Make uniform_random a friend
    template<typename RNG>
    friend BigInt uniform_random(const BigInt& upper, RNG& rng);
};

// ---------------------------------------------------------------
// Free functions
// ---------------------------------------------------------------
inline void swap(BigInt& a, BigInt& b) noexcept { a.swap(b); }
inline BigInt abs(const BigInt& x) {
    BigInt result(x);
    result.negative_ = false;
    return result;
}

// The GMP names for the sign and the three-way comparison.
inline int sgn(const BigInt& x) { return x.sign(); }
inline int cmp(const BigInt& a, const BigInt& b) {
    if (a < b) return -1;
    if (b < a) return 1;
    return 0;
}

// ---------------------------------------------------------------
// uniform_random: generate uniform random BigInt in [0, upper)
// Throws std::invalid_argument when upper is not positive.
// ---------------------------------------------------------------
template<typename RNG>
BigInt uniform_random(const BigInt& upper, RNG& rng) {
    if (upper.sign() <= 0) {
        throw std::invalid_argument(
            "uniform_random: upper bound must be positive");
    }

    std::size_t bits = upper.bit_length();
    std::size_t num_limbs = (bits + 31) / 32;
    std::size_t top_bits = bits % 32;
    std::uint32_t top_mask = (top_bits == 0) ? 0xFFFFFFFFU :
                        ((1U << top_bits) - 1U);

    // Use a uniform distribution for each 32-bit limb
    std::uniform_int_distribution<std::uint32_t> dist(
        0, std::numeric_limits<std::uint32_t>::max());

    BigInt result;

    // Rejection sampling
    while (true) {
        // normalize() below can drop leading zero limbs, so the buffer is
        // restored on every attempt instead of relying on the rejected
        // sample having kept its full length.
        result.limbs_.resize(num_limbs);
        for (std::size_t i = 0; i < num_limbs; ++i) {
            result.limbs_[i] = dist(rng);
        }
        // Mask the top limb
        if (!result.limbs_.empty()) {
            result.limbs_.back() &= top_mask;
        }
        result.normalize();

        if (result < upper) {
            return result;
        }
    }
}

} // namespace bigint

namespace std {

// Lets BigInt key the unordered containers.
template<>
struct hash<bigint::BigInt> {
    std::size_t operator()(const bigint::BigInt& x) const noexcept {
        return x.hash_value();
    }
};

} // namespace std

#endif // BIGINT_BIGINT_HPP
