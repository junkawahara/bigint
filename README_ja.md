# BigInt

[English README](README.md)

C++11 対応のヘッダーオンリー任意精度整数ライブラリです。

BigInt は、外部依存なしに多倍長整数演算を必要とするプロジェクト向けに、
GMP の軽量な代替として開発されました。

## 特徴

- **ヘッダーオンリー** -- `bigint/bigint.hpp` をインクルードするだけで使用可能
- **C++11 対応** -- C++14 以降の機能は不要
- **外部依存なし** -- C++ 標準ライブラリのみを使用
- **符号・絶対値表現** -- リトルエンディアンの 32 ビット limb 配列で格納
- **任意精度** -- 利用可能なメモリのみが制限
- **演算子サポート** -- 加算・減算・乗算、比較、ビット演算、シフト演算子を提供（除算・剰余は提供しません）
- **負数の正しいセマンティクス** -- ビット演算は2の補数として解釈。右シフトは算術シフト（-infinity 方向への丸め）
- **文字列入出力** -- 10 進数文字列の解析と出力
- **乱数生成** -- 棄却サンプリングによる一様乱数の BigInt 生成

## クイックスタート

```cpp
#include <bigint/bigint.hpp>
#include <iostream>

int main() {
    using bigint::BigInt;

    BigInt a("123456789012345678901234567890");
    BigInt b("987654321098765432109876543210");

    std::cout << "a + b = " << a + b << std::endl;
    std::cout << "a * b = " << a * b << std::endl;

    // 100! を計算
    BigInt fact(1);
    for (int i = 2; i <= 100; ++i) {
        fact *= BigInt(i);
    }
    std::cout << "100! = " << fact << std::endl;

    return 0;
}
```

## インストール方法

### 方法 1: ヘッダーファイルをコピー

`include/bigint/bigint.hpp` をプロジェクトにコピーし、インクルードパスを
設定してください。

### 方法 2: CMake の `add_subdirectory`

```cmake
add_subdirectory(path/to/bigint)
target_link_libraries(your_target PRIVATE bigint)
```

### 方法 3: CMake の `FetchContent`

```cmake
include(FetchContent)
FetchContent_Declare(
    bigint
    GIT_REPOSITORY https://github.com/junkawahara/bigint.git
    GIT_TAG main
)
FetchContent_MakeAvailable(bigint)
target_link_libraries(your_target PRIVATE bigint)
```

## API リファレンス

すべての型は `bigint` 名前空間に定義されています。

### コンストラクタ

```cpp
BigInt()                          // ゼロ
BigInt(int value)
BigInt(unsigned int value)
BigInt(long value)
BigInt(unsigned long value)
BigInt(long long value)
BigInt(unsigned long long value)
explicit BigInt(const std::string& str) // 10進数文字列（先頭に '+' または '-' 可）
BigInt(const BigInt& other)       // コピー
BigInt(BigInt&& other)            // ムーブ
```

### 算術演算子

```cpp
BigInt operator+(const BigInt& a, const BigInt& b);
BigInt operator-(const BigInt& a, const BigInt& b);
BigInt operator*(const BigInt& a, const BigInt& b);
BigInt operator+() const;     // 単項プラス
BigInt operator-() const;     // 単項マイナス

BigInt& operator+=(const BigInt& rhs);
BigInt& operator-=(const BigInt& rhs);
BigInt& operator*=(const BigInt& rhs);
```

> **注意:** 除算・剰余演算子は公開 API には含まれていません。

### 比較演算子

```cpp
bool operator==(const BigInt& a, const BigInt& b);
bool operator!=(const BigInt& a, const BigInt& b);
bool operator< (const BigInt& a, const BigInt& b);
bool operator> (const BigInt& a, const BigInt& b);
bool operator<=(const BigInt& a, const BigInt& b);
bool operator>=(const BigInt& a, const BigInt& b);
```

### ビット演算子

ビット演算は値を2の補数として解釈します。

```cpp
BigInt operator~() const;
BigInt operator&(const BigInt& a, const BigInt& b);
BigInt operator|(const BigInt& a, const BigInt& b);
BigInt operator^(const BigInt& a, const BigInt& b);

BigInt& operator&=(const BigInt& rhs);
BigInt& operator|=(const BigInt& rhs);
BigInt& operator^=(const BigInt& rhs);
```

### シフト演算子

負の値に対する右シフトは算術シフト（-infinity 方向への丸め）です。

```cpp
BigInt operator<<(const BigInt& a, std::size_t n);
BigInt operator>>(const BigInt& a, std::size_t n);

BigInt& operator<<=(std::size_t n);
BigInt& operator>>=(std::size_t n);
```

シフト量は符号付き整数やスコープなし列挙型でも指定できます。負のシフト量を
渡した場合は `std::invalid_argument` を送出します。

### 文字列変換

```cpp
std::string to_string() const;
std::string get_str() const;     // to_string() の別名
std::string to_hex_upper() const;

std::ostream& operator<<(std::ostream& os, const BigInt& v);
std::istream& operator>>(std::istream& is, BigInt& v);
```

### ユーティリティ関数

```cpp
int sign() const;                 // -1, 0, 1 のいずれかを返す
bool is_zero() const;
explicit operator bool() const;   // 非ゼロなら true

void swap(BigInt& other) noexcept;
BigInt abs(const BigInt& v);
void swap(BigInt& a, BigInt& b) noexcept;
```

### 乱数生成

```cpp
template<typename RNG>
BigInt uniform_random(const BigInt& upper, RNG& rng);
// [0, upper) の範囲で一様分布の乱数 BigInt を返す。
```

使用例:

```cpp
using bigint::BigInt;

std::mt19937 rng(42);
BigInt r = bigint::uniform_random(BigInt("1000000000000000000000"), rng);
```

## ビルドとテスト

```bash
mkdir build && cd build
cmake ..
make -j4
./tests/bigint_tests
```

テストには [Google Test](https://github.com/google/googletest) (v1.12.1) を
使用しており、CMake の `FetchContent` により自動的にダウンロードされます。

テストが既定でビルドされるのは bigint がトップレベルプロジェクトの場合のみ
です。親プロジェクトからビルドするには `BIGINT_BUILD_TESTS=ON` を指定します。
その際は親プロジェクト側でも `enable_testing()`（または `include(CTest)`）を
トップレベルで呼び出してください。呼び出さない場合、親のビルドディレクトリで
`ctest` を実行してもテストは 1 件も見つかりません（CMake はテストを有効化した
ディレクトリツリーにのみテストを登録するためです）。

## 実装に関する補足

| 項目 | 内容 |
|---|---|
| 内部表現 | 符号・絶対値（sign-magnitude） |
| limb の型 | `std::uint32_t` |
| limb の順序 | リトルエンディアン（最下位 limb が先頭） |
| 加算・減算 | O(n) |
| 乗算 | O(n * m)、筆算アルゴリズム |
| 文字列解析 | 9 桁ずつ処理（基数 10^9） |
| ビット演算 | 一時的に2の補数に変換して処理 |

## ライセンス

[MIT License](LICENSE)
