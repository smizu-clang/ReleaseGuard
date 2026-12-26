# ReleaseGuard

A cross-platform C++ tool for validating WinGet package manifests. The project is under development.

## Current functionality

The CLI supports help, version output, and `validate FILE` for a subset of the WinGet singleton 1.10.0 schema. See [validation coverage](docs/validation-rules.md). Directory input also supports basic multi-file checks.

## Build

Requirements are a C++26 compiler, CMake 3.30 or newer, Ninja, yaml-cpp and GoogleTest with their CMake package configurations.

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
```

Run `build/release-guard --help`, `build/release-guard --version`, or `build/release-guard validate PATH`. Exit codes are 0 for success, 1 for validation errors, and 2 for usage or file errors. On Windows, use the executable path appropriate to your build directory.

## License

Apache License 2.0. See [LICENSE](LICENSE).

---

# ReleaseGuard（日本語）

ReleaseGuard は WinGet マニフェストを検証するクロスプラットフォーム対応の C++ CLI です。現在開発中です。

## 現在の機能

ヘルプ、バージョン表示、`validate FILE` に対応しています。WinGet singleton 1.10.0 の一部のルールを検証します。ディレクトリ入力で複数ファイル形式の基本検証にも対応しています。検証範囲は [文書](docs/validation-rules.md) を参照してください。終了コードは成功 0、検証エラー 1、引数またはファイルエラー 2 です。

## ビルド

C++26 対応コンパイラ、CMake 3.30 以降、Ninja、CMake パッケージ設定を含む yaml-cpp と GoogleTest が必要です。yaml-cpp は YAML 読み込み機能の追加時に必要になります。

上記のコマンドでビルドとテストを実行できます。

## ライセンス

Apache License 2.0 です。[LICENSE](LICENSE) を参照してください。
