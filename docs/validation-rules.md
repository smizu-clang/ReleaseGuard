# Validation coverage

ReleaseGuard currently checks a subset of the WinGet 1.10.0 schemas.

- Required scalar fields and the singleton type and version
- Package identifier components
- Exactly one installer with required architecture, URL and SHA256 fields
- Architecture values, URL scheme and SHA256 format

For directories, ReleaseGuard reads immediate .yaml and .yml files and checks
that there is exactly one version, installer and defaultLocale manifest.
Additional locale manifests are accepted. Package identifiers and versions
must agree across files, and DefaultLocale must match the default locale.
Installer entries receive the same basic checks as singleton entries.

This is an initial implementation. It does not implement the complete schema,
all field constraints, installer type inheritance, or all multi-file rules.
A successful result means the supported checks passed.

Reference [Microsoft singleton schema 1.10.0](https://github.com/microsoft/winget-cli/blob/master/schemas/JSON/manifests/v1.10.0/manifest.singleton.1.10.0.json).

See also the [version](https://github.com/microsoft/winget-cli/blob/master/schemas/JSON/manifests/v1.10.0/manifest.version.1.10.0.json), [installer](https://github.com/microsoft/winget-cli/blob/master/schemas/JSON/manifests/v1.10.0/manifest.installer.1.10.0.json), and [default locale](https://github.com/microsoft/winget-cli/blob/master/schemas/JSON/manifests/v1.10.0/manifest.defaultLocale.1.10.0.json) schemas.
