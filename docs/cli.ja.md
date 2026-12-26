# ReleaseGuard CLI 使用ガイド

## コマンド

```text
release-guard --help
release-guard --version
release-guard validate PATH
```

ビルド先の実行ファイルを指定するか、実行ファイルの場所を PATH に追加します。

```sh
./build/release-guard validate tests/fixtures/singleton-1.28.yaml
./build/release-guard validate tests/fixtures/multi
```

Windows で空白を含むパスを指定するときは引用符で囲みます。

```powershell
build\Release\release-guard.exe validate "C:\manifests\My App"
```

ビルド方式によっては実行ファイルが `build` 直下に配置されます。

## 入力

単一ファイルには singleton マニフェストを指定します。複数ファイル形式では
version、installer、defaultLocale の YAML ファイルを含むディレクトリを指定します。
追加の locale ファイルも使用できます。ディレクトリ直下の `.yaml` と `.yml` を読み込みます。

対応バージョンは 1.28.0 と 1.10.0 です。1.28.0 は同梱した Microsoft の
スキーマを使用します。1.10.0 の検証範囲は限定されています。
詳細は [検証範囲](validation-rules.md) を参照してください。

## 結果

診断にはファイル、取得できる場合は行と列、重要度、コード、メッセージが含まれます。

```text
manifest.yaml:5:16: error RG300: $.PackageLocale: Value does not match the required pattern.
```

終了コードは検証成功 0、マニフェストの内容のエラー 1、引数またはファイル読み込みの
エラー 2 です。診断は標準エラー、成功メッセージは標準出力に出力します。

成功は ReleaseGuard が実装した検証を通過したことを示します。コミュニティへの提出前に
Windows で公式の `winget validate --manifest PATH` も実行し、最新の PR 要件を確認してください。
