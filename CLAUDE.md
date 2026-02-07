# BigInt ライブラリ

GMP のフォールバックとなる自前の多倍長整数ライブラリ。SAPPOROBDD2 で使用。

## 技術仕様

- header-only（`include/bigint/bigint.hpp`）
- C++11 のみ
- 符号付き整数、sign-magnitude 表現
- `std::vector<uint32_t>` little-endian
- 演算: 加減乗、比較、ビット演算（除算は公開APIに含まない）
- テスト: Google Test

## ビルド方法

```bash
mkdir build && cd build
cmake ..
make -j4
./tests/bigint_tests
```
