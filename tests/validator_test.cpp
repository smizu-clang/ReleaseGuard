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

#include "release_guard/yaml_loader.hpp"

namespace {
std::vector<release_guard::ManifestDocument> sample_set() {
    std::vector<release_guard::ManifestDocument> documents;
    const auto directory = std::filesystem::path(__FILE__).parent_path() / "fixtures" / "multi";
    for (const auto name : {"version.yaml", "default.yaml", "installer.yaml"}) {
        const auto path = directory / name;
        const auto loaded = release_guard::load_yaml(path);
        if (loaded.document) documents.push_back({path, *loaded.document});
    }
    return documents;
}
}

TEST(ManifestSet, AcceptsBasicSet) {
    const auto documents = sample_set();
    ASSERT_EQ(documents.size(), 3u);
    EXPECT_TRUE(release_guard::validate_manifest_set(documents).empty());
}

TEST(ManifestSet, ReportsMissingAndDuplicateTypes) {
    auto documents = sample_set();
    ASSERT_EQ(documents.size(), 3u);
    documents[0] = documents[1];
    EXPECT_FALSE(release_guard::validate_manifest_set(documents).empty());
}

TEST(ManifestSet, ReportsInconsistentFields) {
    auto documents = sample_set();
    ASSERT_EQ(documents.size(), 3u);
    documents[1].root["PackageLocale"] = "fr-FR";
    documents[2].root["PackageVersion"] = "2.0";
    EXPECT_EQ(release_guard::validate_manifest_set(documents).size(), 2u);
}

TEST(Schema128, AcceptsSingleton) {
    auto root = YAML::Load(valid);
    root["ManifestVersion"] = "1.28.0";
    const auto errors = release_guard::validate_singleton(root, "modern.yaml");
    for (const auto& error : errors) ADD_FAILURE() << error.message;
}

TEST(Schema128, ChecksNestedFieldsAndPatterns) {
    auto root = YAML::Load(valid);
    root["ManifestVersion"] = "1.28.0";
    root["PackageLocale"] = "invalid_locale";
    root["Installers"][0]["Architecture"] = "unknown";
    root["Installers"][0]["InstallerSha256"] = "123";
    const auto errors = release_guard::validate_singleton(root, "modern.yaml");
    EXPECT_EQ(errors.size(), 3u);
    for (const auto& error : errors) {
        EXPECT_EQ(error.code, "RG300");
        EXPECT_EQ(error.source, "modern.yaml");
        EXPECT_GT(error.line, 0u);
    }
}

TEST(Schema128, ChecksNewDesiredStateConfiguration) {
    auto root = YAML::Load(valid);
    root["ManifestVersion"] = "1.28.0";
    root["DesiredStateConfiguration"]["DSCv3"]["Resources"] =
        YAML::Load("[{Type: 'invalid'}]");
    EXPECT_FALSE(release_guard::validate_singleton(root).empty());
}

TEST(Schema128, ChecksRequiredFieldsAndItemLimits) {
    auto root = YAML::Load(valid);
    root["ManifestVersion"] = "1.28.0";
    root.remove("Publisher");
    root["Installers"].push_back(root["Installers"][0]);
    EXPECT_EQ(release_guard::validate_singleton(root).size(), 2u);
}
