#include "release_guard/validator.hpp"

#include <gtest/gtest.h>

namespace {
constexpr auto valid = R"(PackageIdentifier: Example.App
PackageVersion: 1.0
PackageLocale: en-US
Publisher: Example
PackageName: App
License: MIT
ShortDescription: Example application
ManifestType: singleton
ManifestVersion: 1.10.0
Installers:
  - Architecture: x64
    InstallerUrl: https://example.com/app.exe
    InstallerSha256: aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa
)";
}

TEST(Singleton, AcceptsBasicManifest) {
    EXPECT_TRUE(release_guard::validate_singleton(YAML::Load(valid)).empty());
}

TEST(Singleton, ReportsMissingFieldsAndLocations) {
    const auto errors = release_guard::validate_singleton(YAML::Load("ManifestType: singleton\n"), "test.yaml");
    EXPECT_FALSE(errors.empty());
    EXPECT_EQ(errors.front().source, "test.yaml");
    EXPECT_GT(errors.front().line, 0u);
}

TEST(Singleton, RejectsWrongTypeVersionAndArchitecture) {
    auto root = YAML::Load(valid);
    root["ManifestType"] = "version";
    root["ManifestVersion"] = "9.0.0";
    root["Installers"][0]["Architecture"] = "mystery";
    EXPECT_EQ(release_guard::validate_singleton(root).size(), 3u);
}

TEST(Singleton, RejectsInvalidStructure) {
    EXPECT_FALSE(release_guard::validate_singleton(YAML::Load("[a, b]")).empty());
    auto root = YAML::Load(valid);
    root["Installers"] = YAML::Load("[]");
    EXPECT_FALSE(release_guard::validate_singleton(root).empty());
}

TEST(Singleton, RejectsInvalidIdentifier) {
    auto root = YAML::Load(valid);
    root["PackageIdentifier"] = "invalid";
    EXPECT_EQ(release_guard::validate_singleton(root).size(), 1u);
}

TEST(Singleton, RejectsMalformedInstallerValues) {
    auto root = YAML::Load(valid);
    root["Installers"][0]["InstallerSha256"] = "123";
    root["Installers"][0]["InstallerUrl"] = "file.txt";
    EXPECT_EQ(release_guard::validate_singleton(root).size(), 2u);
}
