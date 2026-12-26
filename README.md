# ReleaseGuard

A cross-platform C++ CLI for validating WinGet package manifests on Windows
and Linux.

## Usage

```sh
release-guard --help
release-guard validate manifest.yaml
release-guard validate ./manifest-directory
```

ReleaseGuard supports schema-based checks for 1.28.0 and partial checks for
1.10.0. Additional WinGet and community submission rules may apply.

Read the [CLI guide](docs/cli.en.md) and [validation coverage](docs/validation-rules.md).

## Build

Requirements are a C++26-capable compiler (MSVC uses its latest language mode),
CMake 3.30 or newer, Ninja, yaml-cpp and GoogleTest with CMake package
configurations.

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
```

On Windows, a Visual Studio generator can also be used. See
[CI configuration](.github/workflows/ci.yml) for a vcpkg example.

## License

ReleaseGuard is licensed under [Apache License 2.0](LICENSE). Bundled Microsoft
schemas are distributed under the [MIT license](schemas/LICENSE-Microsoft.txt).

---

# ReleaseGuard（日本語）

ReleaseGuard は Windows と Linux で動作する WinGet マニフェスト検証 CLI です。

## 使い方

```sh
release-guard --help
release-guard validate manifest.yaml
release-guard validate ./manifest-directory
```

1.28.0 の公式スキーマに基づく検証と、1.10.0 の基本検証に対応しています。
WinGet やコミュニティへの提出には追加要件が適用される場合があります。

[CLI 使用ガイド](docs/cli.ja.md)と[検証範囲](docs/validation-rules.md)を参照してください。

## ビルド

C++26 対応コンパイラ（MSVC は最新言語モード）、CMake 3.30 以降、
Ninja、yaml-cpp、GoogleTest が必要です。上記のビルドコマンドで
ビルドとテストを実行できます。Windows の vcpkg 利用例は
[CI 設定](.github/workflows/ci.yml)を参照してください。

## ライセンス

ReleaseGuard は [Apache License 2.0](LICENSE) です。同梱の Microsoft
スキーマには [MIT ライセンス](schemas/LICENSE-Microsoft.txt)が適用されます。

Distribution preparation is documented in [Distribution status](docs/distribution.md).
