#include "release_guard/yaml_loader.hpp"

#include <gtest/gtest.h>

#include <sstream>

using namespace release_guard;

TEST(YamlLoader, ParsesMapping) {
    const auto result = parse_yaml("PackageIdentifier: Example.App\n", "manifest.yaml");
    ASSERT_TRUE(result.succeeded());
    EXPECT_TRUE(result.diagnostics.empty());
    EXPECT_EQ((*result.document)["PackageIdentifier"].as<std::string>(), "Example.App");
}

TEST(YamlLoader, ReportsSyntaxLocation) {
    const auto result = parse_yaml("key: [one, two\n", "manifest.yaml");
    ASSERT_FALSE(result.succeeded());
    ASSERT_EQ(result.diagnostics.size(), 1u);
    const auto& diagnostic = result.diagnostics.front();
    EXPECT_EQ(diagnostic.code, "RG100");
    EXPECT_EQ(diagnostic.severity, Severity::error);
    EXPECT_GT(diagnostic.line, 0u);
    EXPECT_GT(diagnostic.column, 0u);
    std::ostringstream output;
    print_diagnostic(output, diagnostic);
    EXPECT_NE(output.str().find("manifest.yaml:"), std::string::npos);
}

TEST(YamlLoader, RejectsEmptyDocuments) {
    for (const auto text : {"", "# comment\n", "---\n", "null\n"}) {
        const auto result = parse_yaml(text);
        ASSERT_FALSE(result.succeeded());
        ASSERT_EQ(result.diagnostics.size(), 1u);
        EXPECT_EQ(result.diagnostics.front().code, "RG101");
    }
}

TEST(YamlLoader, RejectsMultipleDocuments) {
    const auto result = parse_yaml("a: 1\n---\nb: 2\n");
    ASSERT_FALSE(result.succeeded());
    ASSERT_EQ(result.diagnostics.size(), 1u);
    EXPECT_EQ(result.diagnostics.front().code, "RG102");
}

TEST(YamlLoader, ReportsMissingFile) {
    const auto result = load_yaml(std::filesystem::path(__FILE__) / "missing.yaml");
    ASSERT_FALSE(result.succeeded());
    ASSERT_EQ(result.diagnostics.size(), 1u);
    EXPECT_EQ(result.diagnostics.front().code, "RG103");
}

TEST(YamlLoader, ReadsFile) {
    // The test source is not YAML, so use a checked-in fixture.
    const auto path = std::filesystem::path(__FILE__).parent_path() / "fixtures" / "sample.yaml";
    const auto result = load_yaml(path);
    ASSERT_TRUE(result.succeeded());
    EXPECT_EQ((*result.document)["PackageIdentifier"].as<std::string>(), "Example.App");
}

TEST(Diagnostic, FormatsWarningWithoutLocation) {
    std::ostringstream output;
    print_diagnostic(output, {Severity::warning, "RG200", {}, 0, 0, "Example warning."});
    EXPECT_EQ(output.str(), "warning RG200: Example warning.\n");
}

TEST(YamlLoader, RejectsDirectory) {
    const auto result = load_yaml(std::filesystem::path(__FILE__).parent_path());
    ASSERT_FALSE(result.succeeded());
    ASSERT_EQ(result.diagnostics.size(), 1u);
    EXPECT_EQ(result.diagnostics.front().code, "RG103");
}
