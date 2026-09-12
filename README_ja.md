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
- **文字列入出力** -- 2〜36 の任意の基数で解析・出力（既定は 10 進）
- **GMP 互換の変換 API** -- `get_str()`、`get_ui()`、`get_si()`、`get_d()`、`get_d_2exp()`、`fits_*_p()` は `mpz_class` と同じ仕様なので、GMP 向けに書かれたコードを少ない変更で移植可能
- **ハッシュ対応** -- `std::hash` を特殊化しており、`std::unordered_map` / `std::unordered_set` のキーに使用可能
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
設定してください。ヘッダーファイル自体に MIT の著作権表示と許諾条項が
含まれているため、ヘッダー単体の再配布でもライセンス条件を満たします
（`LICENSE` も併せてコピーすることを推奨します）。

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
    GIT_TAG main  # 下記の注意を参照
)
FetchContent_MakeAvailable(bigint)
target_link_libraries(your_target PRIVATE bigint)
```

`main` は移動するブランチのため、利用側のコミットが同じでも取得時期に
よって異なる BigInt がビルドされます。再現性が必要な場合は `GIT_TAG` を
コミットハッシュ（またはリリースタグ）に固定してください。

### 方法 4: インストール済みパッケージを `find_package` で利用

`cmake --install` により、ヘッダ・`bigintConfig.cmake`・バージョンファイルが
インストール先に配置されます。

```bash
cmake -S . -B build -DBIGINT_BUILD_TESTS=OFF
cmake --install build --prefix /path/to/prefix
```

別プロジェクトからは（標準以外の場所にインストールした場合は `cmake` に
`-DCMAKE_PREFIX_PATH=/path/to/prefix` を渡した上で）パッケージを検索し、
`bigint::bigint` ターゲットにリンクします。

```cmake
find_package(bigint 0.1 REQUIRED)
target_link_libraries(your_target PRIVATE bigint::bigint)
```

ヘッダは `BIGINT_VERSION_MAJOR`、`BIGINT_VERSION_MINOR`、
`BIGINT_VERSION_PATCH` を定義しており、CMake パッケージのバージョンも
ここから取得されます。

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
explicit BigInt(const std::string& str, int base = 10) // 指定基数の数字列
explicit BigInt(const char* str, int base = 10)        // C 文字列版
BigInt(const BigInt& other)       // コピー
BigInt(BigInt&& other)            // ムーブ
```

文字列コンストラクタは、省略可能な先頭の `+` / `-` に続く 1 文字以上の
数字列を、指定した基数（2〜36）で解釈します。英字 `a`〜`z`（大文字小文字は
問わない）は 10〜35 の数字を表します。空白、桁区切り、`0x` などの基数
接頭辞は受け付けず `std::invalid_argument` を送出します。空文字列、
2〜36 以外の基数、`const char*` のヌルポインタも同様です。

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

シフト量は他の整数型やスコープなし列挙型でも指定できます。負のシフト量を
渡した場合は `std::invalid_argument` を、`std::size_t` で表現できない
シフト量を渡した場合は（切り詰めて別のシフトにするのではなく）
`std::out_of_range` を送出します。それ以外の型（特に浮動小数点型）の
シフト量はコンパイル時に拒否されるため、検査より前に切り捨てや未定義動作を
伴う変換が起きることはありません。

### 文字列変換

```cpp
std::string get_str(int base = 10) const; // 指定基数の数字列
std::string to_string() const;            // get_str(10) と同じ
std::string to_hex_upper() const;         // get_str(-16) と同じ

std::ostream& operator<<(std::ostream& os, const BigInt& v);
std::istream& operator>>(std::istream& is, BigInt& v);
```

`get_str()` は `mpz_get_str()` に倣い、基数 2〜36 では 10〜35 の数字に
小文字 `a`〜`z` を、基数 -2〜-36 では大文字を使います。負の値には先頭に
`-` が付き、基数接頭辞やパディングはなく、ゼロはどの基数でも `"0"` です。
それ以外の基数は `std::invalid_argument` を送出します。解析・出力とも、
2 の冪の基数では線形時間、それ以外では limb 数の 2 乗に比例します。

いずれのストリーム演算子も 10 進数専用で、ストリームの数値書式状態
（`std::hex`、`std::oct`、`std::showbase`、`std::showpos`、
`std::uppercase`）は無視します。16 進表記が必要な場合は `to_hex_upper()`
を使用してください。

値は文字列として挿入されるため、`std::internal` を指定した場合の詰め物は
組み込み整数のように符号と数字の間（`-     42`）ではなく符号の前
（`     -42`）に入ります。`std::left`、`std::right`、`std::setw`、
`std::setfill` は通常の文字列と同じように働きます。

`operator>>` は組み込み整数型の抽出と同じ挙動です。先頭の空白を読み飛ばし、
省略可能な `+`/`-` に続く最長の 10 進数字列のみを消費し、数値の一部に
なり得ない最初の文字はストリームに残します。数字が 1 文字も見つからない
場合は `failbit` を立てて代入先を 0 にします。抽出すべき入力がそもそも
残っていない場合は、代入先の値を変更しません。

### ユーティリティ関数

```cpp
int sign() const;                 // -1, 0, 1 のいずれかを返す
bool is_zero() const;
explicit operator bool() const;   // 非ゼロなら true

std::size_t bit_length() const;   // 絶対値のビット数（ゼロは 0）

void swap(BigInt& other) noexcept;
BigInt abs(const BigInt& v);
int sgn(const BigInt& v);                    // v.sign() と同じ
int cmp(const BigInt& a, const BigInt& b);   // -1, 0, 1 のいずれか
void swap(BigInt& a, BigInt& b) noexcept;
```

### 組み込み型への変換

いずれも同名の `mpz_class` メンバと同じ仕様です。

```cpp
bool fits_ulong_p() const;   bool fits_slong_p() const;
bool fits_uint_p() const;    bool fits_sint_p() const;
bool fits_ushort_p() const;  bool fits_sshort_p() const;

unsigned long get_ui() const;    // 絶対値の下位ビット。符号は無視
long get_si() const;             // long に収まればその値
double get_d() const;            // ゼロ方向に切り捨て。範囲外なら +/-inf
double get_d_2exp(long* exp) const; // 0.5 <= |d| < 1 の d を返し、値 = d * 2^exp
```

`get_ui()` と `get_si()` は、値が収まる場合はその値を、収まらない場合は
`mpz_get_ui()` / `mpz_get_si()` と同様に下位ビットのみを返します。全体の
値が必要な場合は対応する `fits_*_p()` で先に確認してください。`get_d()` は
上位 53 ビットを保持して残りを捨て（`mpz_get_d()` と同じゼロ方向への
切り捨て）、`double` の範囲を超える場合は無限大を返します。
`get_d_2exp()` はオーバーフローしないため、任意の大きさの 2 値の比を
`double` として求める手段になります（BigInt には除算がありません）:

```cpp
long ea, eb;
double da = a.get_d_2exp(&ea);
double db = b.get_d_2exp(&eb);
double ratio = std::ldexp(da / db, static_cast<int>(ea - eb));
```

### ハッシュ

`std::hash<bigint::BigInt>` を特殊化しており、`operator==` と整合するため、
`BigInt` を `std::unordered_map` / `std::unordered_set` のキーにできます。
ハッシュ値はライブラリのバージョンやプラットフォームをまたいで安定では
ありません。

### 乱数生成

```cpp
template<typename RNG>
BigInt uniform_random(const BigInt& upper, RNG& rng);
// [0, upper) の範囲で一様分布の乱数 BigInt を返す。
// upper が正でない場合は std::invalid_argument を送出する。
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
使用しており、CMake の `FetchContent` により `release-1.12.1` タグの
コミットハッシュを固定して自動的にダウンロードされます。親プロジェクトが
既に GoogleTest のターゲット（`GTest::gtest_main` または `gtest_main`）を
定義している場合は、二重取得せずにそれを再利用します。

`BIGINT_STRICT_WARNINGS=ON` を指定すると、テスト（したがってヘッダ）を
`-Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Wshadow -Werror`
（MSVC では `/W4 /WX`）でコンパイルします。`.github/workflows` の
GitHub Actions ワークフローは、この設定で GCC と Clang、AddressSanitizer と
UndefinedBehaviorSanitizer、32 bit ビルド、MSVC のそれぞれでテストを
ビルド・実行します。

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
| 文字列変換 | 10 進は 10^9 ずつ、他の基数は base^k ずつ処理。2 の冪の基数はビット群を直接読み出し |
| ビット演算 | 一時的に2の補数に変換して処理 |

## ライセンス

[MIT License](LICENSE)
