#include "../CliOptions.h"

#include <gtest/gtest.h>

TEST(CliOptionsTest, DefaultsToDataSampleJsonAndBothViews) {
    const char* argv[] = {"DataMonitor"};

    CliOptions options = parseCliOptions(1, const_cast<char**>(argv));

    EXPECT_EQ(options.dataFile, std::filesystem::path("data/sample.json"));
    EXPECT_TRUE(options.showList);
    EXPECT_TRUE(options.showSummary);
}

TEST(CliOptionsTest, DataFileOverridesDefaultPath) {
    const char* argv[] = {"DataMonitor", "--data-file", "fixtures/sample.json"};

    CliOptions options = parseCliOptions(3, const_cast<char**>(argv));

    EXPECT_EQ(options.dataFile, std::filesystem::path("fixtures/sample.json"));
}

TEST(CliOptionsTest, ListFlagAloneDisablesDefaultSummary) {
    const char* argv[] = {"DataMonitor", "--list"};

    CliOptions options = parseCliOptions(2, const_cast<char**>(argv));

    EXPECT_TRUE(options.showList);
    EXPECT_FALSE(options.showSummary);
}

TEST(CliOptionsTest, SummaryFlagAloneDisablesDefaultList) {
    const char* argv[] = {"DataMonitor", "--summary"};

    CliOptions options = parseCliOptions(2, const_cast<char**>(argv));

    EXPECT_FALSE(options.showList);
    EXPECT_TRUE(options.showSummary);
}

TEST(CliOptionsTest, BothFlagsCanBeRequestedExplicitly) {
    const char* argv[] = {"DataMonitor", "--list", "--summary"};

    CliOptions options = parseCliOptions(3, const_cast<char**>(argv));

    EXPECT_TRUE(options.showList);
    EXPECT_TRUE(options.showSummary);
}
