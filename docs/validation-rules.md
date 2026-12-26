# Validation coverage / 検証範囲

## 1.28.0

The five Microsoft schemas for singleton, version, installer, defaultLocale
and locale are bundled in [schemas/1.28.0](../schemas/1.28.0).
The validator evaluates the schema keywords used by these files, including
required fields, scalar constraints, enumerations, patterns, arrays and
local references. Schema files are from
[Microsoft winget-cli](https://github.com/microsoft/winget-cli/tree/master/schemas/JSON/manifests/v1.28.0)
and are distributed under the [MIT license](../schemas/LICENSE-Microsoft.txt).

YAML scalars are accepted as strings for string fields, including unquoted
numeric-looking versions. Integer and boolean fields are checked separately.
This implementation does not claim general JSON Schema support. Unknown
properties are allowed where the schema permits them.

## 1.10.0

Legacy support checks required fields, identifier components, installer
architecture, URL scheme and SHA256 format. Coverage is partial.

## Directories

A directory must contain one version, one installer and one defaultLocale
manifest. Additional locale files are accepted. Package identifiers, package
versions and manifest versions must agree across files. DefaultLocale must
match the default locale's PackageLocale, and locale values must be unique.

## Limitations / 制限

Schema checks do not implement all WinGet client or community submission
rules, including installer-type inheritance and all cross-field rules.
A passing result does not guarantee acceptance by the community repository.

1.28.0 は同梱した公式スキーマの制約を検証します。1.10.0 は基本的な項目の
一部を検証します。WinGet クライアント固有の処理や提出時の追加要件には
未対応のものがあります。詳細な操作方法は
[日本語ガイド](cli.ja.md)と[英語ガイド](cli.en.md)を参照してください。
