#include "release_guard/cli.hpp"

#include <gtest/gtest.h>

#include <array>
#include <filesystem>
#include <sstream>
#include <string_view>

TEST(Cli, DefaultShowsHelp) {
    std::ostringstream output, errors;
    EXPECT_EQ(release_guard::run_cli({}, output, errors), 0);
    EXPECT_NE(output.str().find("Usage:"), std::string::npos);
    EXPECT_TRUE(errors.str().empty());
}

TEST(Cli, ExplicitHelp) {
    constexpr std::array<std::string_view, 1> args{"--help"};
    std::ostringstream output, errors;
    EXPECT_EQ(release_guard::run_cli(args, output, errors), 0);
    EXPECT_NE(output.str().find("--version"), std::string::npos);
}

TEST(Cli, Version) {
    constexpr std::array<std::string_view, 1> args{"--version"};
    std::ostringstream output, errors;
    EXPECT_EQ(release_guard::run_cli(args, output, errors), 0);
    EXPECT_NE(output.str().find("release-guard "), std::string::npos);
    EXPECT_TRUE(errors.str().empty());
}

TEST(Cli, InvalidArguments) {
    constexpr std::array<std::string_view, 2> args{"--help", "extra"};
    std::ostringstream output, errors;
    EXPECT_EQ(release_guard::run_cli(args, output, errors), 2);
    EXPECT_TRUE(output.str().empty());
    EXPECT_FALSE(errors.str().empty());
}

TEST(Cli, ValidatesManifestDirectory) {
    const auto directory = std::filesystem::path(__FILE__).parent_path() / "fixtures" / "multi";
    const auto path = directory.string();
    const std::array<std::string_view, 2> args{"validate", path};
    std::ostringstream output, errors;
    EXPECT_EQ(release_guard::run_cli(args, output, errors), 0);
    EXPECT_TRUE(errors.str().empty());
    EXPECT_NE(output.str().find("passed"), std::string::npos);
}

TEST(Cli, ReportsMissingFile) {
    const auto path = (std::filesystem::path(__FILE__) / "missing.yaml").string();
    const std::array<std::string_view, 2> args{"validate", path};
    std::ostringstream output, errors;
    EXPECT_EQ(release_guard::run_cli(args, output, errors), 2);
    EXPECT_NE(errors.str().find("RG103"), std::string::npos);
}
