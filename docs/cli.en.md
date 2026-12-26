# ReleaseGuard CLI guide

## Commands

```text
release-guard --help
release-guard --version
release-guard validate PATH
```

Run the executable from your build directory, or add it to your PATH.

```sh
./build/release-guard validate tests/fixtures/singleton-1.28.yaml
./build/release-guard validate tests/fixtures/multi
```

On Windows, quote paths containing spaces, for example
`build\Release\release-guard.exe validate "C:\manifests\My App"`.
A single-config build may place the executable directly under `build`.

## Input

A file must be a singleton manifest. For a multi-file manifest, pass the
directory containing the version, installer and defaultLocale YAML files.
Additional locale files may be included. ReleaseGuard reads immediate
`.yaml` and `.yml` files in that directory.

The supported manifest versions are 1.28.0 and 1.10.0. Version 1.28.0 uses
bundled Microsoft schemas. Version 1.10.0 uses a limited set of checks.
See [validation coverage](validation-rules.md) for limitations.

## Results

Diagnostics include the file, location when available, severity, code and
message. For example

```text
manifest.yaml:5:16: error RG300: $.PackageLocale: Value does not match the required pattern.
```

Exit codes are 0 for a passing result, 1 for invalid manifest content and
2 for invalid command arguments or file access errors. Diagnostics go to
standard error. Success messages go to standard output.

A passing result covers ReleaseGuard's implemented checks. Before submitting
to the community repository, also run the official `winget validate --manifest PATH`
on Windows and follow the current pull request requirements.
