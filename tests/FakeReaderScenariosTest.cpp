#include <iostream>

#include <gtest/gtest.h>

#include "../Formatter.h"
#include "../MonitoringLogic.h"
#include "OutputCapture.h"
#include "fakes/FakeJsonReader.h"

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

// Reader -> MonitoringLogic -> Formatter로 이어지는 전체 파이프라인을 Fake Reader로 재현한다.
TEST(FakeReaderScenariosTest, FixedDataProducesSortedListAndSummary) {
    ReadResult result;
    result.status = ReadStatus::Success;
    result.records = {
        makeRecord("S-002", "B", 20.0, 80.0, 0),
        makeRecord("S-001", "A", 10.0, 90.0, 100),
    };
    FakeJsonReader reader(result);

    ReadResult read = reader.read();
    std::vector<SampleRecord> sorted = MonitoringLogic::sortedBySampleCode(read.records);
    SummaryResult summary = MonitoringLogic::computeSummary(read.records);

    std::string listOutput = Formatter::formatList(sorted);
    std::string summaryOutput = Formatter::formatSummary(summary);

    EXPECT_LT(listOutput.find("S-001"), listOutput.find("S-002"));
    EXPECT_TRUE(Contains(summaryOutput, "전체 Sample 수: 2"));
    EXPECT_TRUE(Contains(summaryOutput, "총 재고: 100 ea"));
    EXPECT_TRUE(Contains(summaryOutput, "재고 0인 Sample 수: 1"));
}

TEST(FakeReaderScenariosTest, EmptyRecordsProduceNormalNotErrorOutput) {
    ReadResult result;
    result.status = ReadStatus::Success;
    result.records = {};
    FakeJsonReader reader(result);

    ReadResult read = reader.read();
    ASSERT_TRUE(read.isSuccess());
    std::string listOutput = Formatter::formatList(read.records);
    SummaryResult summary = MonitoringLogic::computeSummary(read.records);
    std::string summaryOutput = Formatter::formatSummary(summary);

    EXPECT_TRUE(Contains(listOutput, "등록된 시료가 없습니다"));
    EXPECT_TRUE(Contains(summaryOutput, "전체 Sample 수: 0"));
    EXPECT_TRUE(Contains(summaryOutput, "총 재고: 0 ea"));
}

TEST(FakeReaderScenariosTest, FileNotFoundReportsPathWithoutCrashing) {
    ReadResult result;
    result.status = ReadStatus::FileNotFound;
    result.path = "missing/sample.json";
    FakeJsonReader reader(result);

    ReadResult read = reader.read();
    ASSERT_FALSE(read.isSuccess());
    std::string errorOutput = Formatter::formatError(read);

    EXPECT_TRUE(Contains(errorOutput, "missing/sample.json"));
}

TEST(FakeReaderScenariosTest, MalformedJsonIsReportedAsError) {
    ReadResult result;
    result.status = ReadStatus::MalformedJson;
    result.path = "broken.json";
    FakeJsonReader reader(result);

    std::string errorOutput = Formatter::formatError(reader.read());

    EXPECT_TRUE(Contains(errorOutput, "손상된 JSON"));
}

TEST(FakeReaderScenariosTest, UnsupportedSchemaVersionIsDistinctFromMalformedJson) {
    ReadResult result;
    result.status = ReadStatus::UnsupportedSchemaVersion;
    result.path = "old.json";
    result.detail = "schemaVersion=2";
    FakeJsonReader reader(result);

    std::string errorOutput = Formatter::formatError(reader.read());

    EXPECT_TRUE(Contains(errorOutput, "지원하지 않는 schemaVersion"));
    EXPECT_TRUE(Contains(errorOutput, "schemaVersion=2"));
}

TEST(FakeReaderScenariosTest, InvalidRecordDataIsReportedAsError) {
    ReadResult result;
    result.status = ReadStatus::InvalidRecordData;
    result.path = "partial.json";
    result.detail = "stock 누락";
    FakeJsonReader reader(result);

    std::string errorOutput = Formatter::formatError(reader.read());

    EXPECT_TRUE(Contains(errorOutput, "손상된 데이터"));
    EXPECT_TRUE(Contains(errorOutput, "stock 누락"));
}

// Console 계층에서 실제로 std::cout에 출력하는 경로를 OutputCapture로 캡처해 검증한다
// (Step 1에서 준비한 출력 캡처 방식의 실사용 예시).
TEST(FakeReaderScenariosTest, ConsoleOutputCanBeCapturedViaOutputCapture) {
    ReadResult result;
    result.status = ReadStatus::Success;
    result.records = {makeRecord("S-001", "A", 10.0, 90.0, 100)};
    FakeJsonReader reader(result);

    ReadResult read = reader.read();
    std::vector<SampleRecord> sorted = MonitoringLogic::sortedBySampleCode(read.records);
    SummaryResult summary = MonitoringLogic::computeSummary(read.records);

    std::string captured;
    {
        OutputCapture capture;
        std::cout << Formatter::formatList(sorted);
        std::cout << Formatter::formatSummary(summary);
        captured = capture.str();
    }

    EXPECT_TRUE(Contains(captured, "S-001"));
    EXPECT_TRUE(Contains(captured, "전체 Sample 수: 1"));
}

}  // namespace
