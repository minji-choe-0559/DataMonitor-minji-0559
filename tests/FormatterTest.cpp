#include "../Formatter.h"

#include <gtest/gtest.h>

namespace {

testing::AssertionResult Contains(const std::string& haystack, const std::string& needle) {
    if (haystack.find(needle) != std::string::npos) {
        return testing::AssertionSuccess();
    }
    return testing::AssertionFailure()
           << "\"" << haystack << "\"에 \"" << needle << "\"가 없습니다";
}

SampleRecord makeRecord(std::string sampleCode, std::string name, double avgProcessTime,
                        double yieldRate, int stock) {
    SampleRecord record;
    record.sampleCode = std::move(sampleCode);
    record.name = std::move(name);
    record.avgProcessTime = avgProcessTime;
    record.yieldRate = yieldRate;
    record.stock = stock;
    return record;
}

TEST(FormatterTest, FormatListOnEmptyRecordsReportsNoSamples) {
    std::string output = Formatter::formatList({});

    EXPECT_TRUE(Contains(output, "등록된 시료가 없습니다"));
}

TEST(FormatterTest, FormatListIncludesEachRecordField) {
    std::vector<SampleRecord> records = {makeRecord("S-001", "Sample A", 12.5, 97.3, 100)};

    std::string output = Formatter::formatList(records);

    EXPECT_TRUE(Contains(output, "S-001"));
    EXPECT_TRUE(Contains(output, "Sample A"));
    EXPECT_TRUE(Contains(output, "12.5"));
    EXPECT_TRUE(Contains(output, "97.3"));
    EXPECT_TRUE(Contains(output, "100"));
}

TEST(FormatterTest, FormatSummaryReportsCountAndTotalStock) {
    SummaryResult summary;
    summary.sampleCount = 2;
    summary.totalStock = 150;
    summary.averageYield = 80.0;
    summary.averageProcessTime = 20.0;
    summary.zeroStockCount = 1;

    std::string output = Formatter::formatSummary(summary);

    EXPECT_TRUE(Contains(output, "전체 Sample 수: 2"));
    EXPECT_TRUE(Contains(output, "총 재고: 150 ea"));
    EXPECT_TRUE(Contains(output, "80.0%"));
    EXPECT_TRUE(Contains(output, "20.0분"));
    EXPECT_TRUE(Contains(output, "재고 0인 Sample 수: 1"));
}

TEST(FormatterTest, FormatSummaryOnEmptyRecordsShowsNotApplicableAverages) {
    SummaryResult summary;

    std::string output = Formatter::formatSummary(summary);

    EXPECT_TRUE(Contains(output, "전체 Sample 수: 0"));
    EXPECT_TRUE(Contains(output, "총 재고: 0 ea"));
    EXPECT_TRUE(Contains(output, "N/A"));
}

TEST(FormatterTest, FormatErrorIncludesPathForFileNotFound) {
    ReadResult result;
    result.status = ReadStatus::FileNotFound;
    result.path = "C:\\data\\sample.json";

    std::string output = Formatter::formatError(result);

    EXPECT_TRUE(Contains(output, "파일을 찾을 수 없습니다"));
    EXPECT_TRUE(Contains(output, "C:\\data\\sample.json"));
}

TEST(FormatterTest, FormatErrorDistinguishesSchemaVersionFromMalformedJson) {
    ReadResult malformed;
    malformed.status = ReadStatus::MalformedJson;
    malformed.path = "sample.json";

    ReadResult badVersion;
    badVersion.status = ReadStatus::UnsupportedSchemaVersion;
    badVersion.path = "sample.json";
    badVersion.detail = "schemaVersion=2";

    std::string malformedOutput = Formatter::formatError(malformed);
    std::string badVersionOutput = Formatter::formatError(badVersion);

    EXPECT_TRUE(Contains(malformedOutput, "손상된 JSON"));
    EXPECT_TRUE(Contains(badVersionOutput, "지원하지 않는 schemaVersion"));
    EXPECT_TRUE(Contains(badVersionOutput, "schemaVersion=2"));
    EXPECT_NE(malformedOutput, badVersionOutput);
}

}  // namespace
