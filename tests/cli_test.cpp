#include "release_guard/cli.hpp"

#include <gtest/gtest.h>

#include <array>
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
