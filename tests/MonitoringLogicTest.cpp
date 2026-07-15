#include "../MonitoringLogic.h"

#include <gtest/gtest.h>

namespace {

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

TEST(MonitoringLogicTest, SortedBySampleCodeOrdersAscending) {
    std::vector<SampleRecord> records = {
        makeRecord("S-003", "C", 1.0, 90.0, 10),
        makeRecord("S-001", "A", 1.0, 90.0, 10),
        makeRecord("S-002", "B", 1.0, 90.0, 10),
    };

    std::vector<SampleRecord> sorted = MonitoringLogic::sortedBySampleCode(records);

    ASSERT_EQ(sorted.size(), 3u);
    EXPECT_EQ(sorted[0].sampleCode, "S-001");
    EXPECT_EQ(sorted[1].sampleCode, "S-002");
    EXPECT_EQ(sorted[2].sampleCode, "S-003");
}

TEST(MonitoringLogicTest, SortedBySampleCodeIsStableForEqualKeys) {
    std::vector<SampleRecord> records = {
        makeRecord("S-001", "First", 1.0, 90.0, 10),
        makeRecord("S-001", "Second", 1.0, 90.0, 20),
    };

    std::vector<SampleRecord> sorted = MonitoringLogic::sortedBySampleCode(records);

    ASSERT_EQ(sorted.size(), 2u);
    EXPECT_EQ(sorted[0].name, "First");
    EXPECT_EQ(sorted[1].name, "Second");
}

TEST(MonitoringLogicTest, SortedBySampleCodeHandlesEmptyInput) {
    std::vector<SampleRecord> records;

    std::vector<SampleRecord> sorted = MonitoringLogic::sortedBySampleCode(records);

    EXPECT_TRUE(sorted.empty());
}

TEST(MonitoringLogicTest, ComputeSummaryOnEmptyRecordsReturnsZeroCountsAndNoAverages) {
    std::vector<SampleRecord> records;

    SummaryResult summary = MonitoringLogic::computeSummary(records);

    EXPECT_EQ(summary.sampleCount, 0u);
    EXPECT_EQ(summary.totalStock, 0);
    EXPECT_EQ(summary.zeroStockCount, 0u);
    EXPECT_FALSE(summary.averageYield.has_value());
    EXPECT_FALSE(summary.averageProcessTime.has_value());
}

TEST(MonitoringLogicTest, ComputeSummaryAggregatesStockAndAverages) {
    std::vector<SampleRecord> records = {
        makeRecord("S-001", "A", 10.0, 90.0, 100),
        makeRecord("S-002", "B", 20.0, 80.0, 0),
        makeRecord("S-003", "C", 30.0, 70.0, 50),
    };

    SummaryResult summary = MonitoringLogic::computeSummary(records);

    EXPECT_EQ(summary.sampleCount, 3u);
    EXPECT_EQ(summary.totalStock, 150);
    EXPECT_EQ(summary.zeroStockCount, 1u);
    ASSERT_TRUE(summary.averageYield.has_value());
    EXPECT_DOUBLE_EQ(*summary.averageYield, 80.0);
    ASSERT_TRUE(summary.averageProcessTime.has_value());
    EXPECT_DOUBLE_EQ(*summary.averageProcessTime, 20.0);
}

TEST(MonitoringLogicTest, ComputeSummaryCountsAllZeroStockRecords) {
    std::vector<SampleRecord> records = {
        makeRecord("S-001", "A", 1.0, 90.0, 0),
        makeRecord("S-002", "B", 1.0, 90.0, 0),
    };

    SummaryResult summary = MonitoringLogic::computeSummary(records);

    EXPECT_EQ(summary.zeroStockCount, 2u);
    EXPECT_EQ(summary.totalStock, 0);
}

}  // namespace
