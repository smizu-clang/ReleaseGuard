# Validation coverage

ReleaseGuard currently checks a subset of the WinGet singleton 1.10.0 schema.

- Required scalar fields and the singleton type and version
- Package identifier components
- Exactly one installer with required architecture, URL and SHA256 fields
- Architecture values, URL scheme and SHA256 format

This is an initial implementation. It does not implement the complete schema,
all field constraints, installer type inheritance, or multi-file manifests.
A successful result means the supported checks passed.

Reference [Microsoft singleton schema 1.10.0](https://github.com/microsoft/winget-cli/blob/master/schemas/JSON/manifests/v1.10.0/manifest.singleton.1.10.0.json).
