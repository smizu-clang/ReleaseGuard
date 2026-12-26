# Distribution status

ReleaseGuard has CMake install rules and CPack configuration. Windows builds
can generate an NSIS installer with NSIS installed. Linux builds generate a
portable tar archive. The archive uses the system's shared libraries.

```sh
cmake --build build --config Release
cmake --install build --config Release --prefix /path/to/staging
cpack --config build/CPackConfig.cmake -C Release
```

On Windows, use a suitable staging path and ensure NSIS is available.
The Windows installer still needs to be tested on a clean Windows machine
before publication, including silent installation and the runtime dependencies.

## WinGet

Publish a versioned Windows installer at a stable public URL. Create the
version, installer and defaultLocale manifests with the actual installer URL
and SHA256. Validate with the official `winget validate --manifest PATH` and
test installation before submitting a pull request to
[microsoft/winget-pkgs](https://github.com/microsoft/winget-pkgs).

## Ubuntu PPA

A Launchpad PPA requires a Launchpad owner and archive name, an Ubuntu target
series, and an uploaded OpenPGP signing key. Prepare Debian source packaging
for the selected Ubuntu series, build and sign the source package, then
upload its .changes file to the PPA. Launchpad builds the binary packages.
A CPack tar archive is not a PPA upload.

See the [Launchpad upload guide](https://ubuntu.com/docs/launchpad/user/Packaging/PPA/Uploading/)
and [Ubuntu packaging guide](https://ubuntu.com/project/docs/contributors/new-package/upload-packages-to-a-ppa/).

No public release or PPA upload has been made as part of this setup.

## 日本語

Windows は NSIS インストーラー、Linux は tar アーカイブを CPack で生成できます。
Windows の実機検証と公開リリースが必要です。WinGet 申請には実際の
インストーラー URL と SHA256 を含むマニフェストを用意し、公式の
`winget validate` とインストール試験を実施します。

Ubuntu PPA には Launchpad の所有者、PPA 名、対象 Ubuntu バージョン、
登録済み OpenPGP 署名鍵が必要です。Debian ソースパッケージを作成して
署名し、.changes ファイルをアップロードします。Launchpad がバイナリをビルドします。
現在、公開リリースと PPA へのアップロードは未実施です。
