#include <fstream>
#include <sstream>

#include <gtest/gtest.h>

#include "../FileJsonReader.h"
#include "../MonitoringLogic.h"
#include "TempJsonFile.h"

namespace {

std::filesystem::path fixturePath() {
    return std::filesystem::path("tests") / "fixtures" / "dummy_data_generator_sample.json";
}

std::string readFileContent(const std::filesystem::path& path) {
    std::ifstream file(path, std::ios::binary);
    std::ostringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

}  // namespace

// DummyDataGenerator-minji-0559가 아직 이 워크스페이스에 없으므로, 동일한 v1 계약 포맷의
// 정적 fixture로 "실제 JSON 파일을 그대로 조회" 시나리오를 재현한다. DummyDataGenerator가
// 준비되면 이 fixture를 실제 산출물로 교체해 동일한 테스트를 재사용할 수 있다.
TEST(CompatibilityTest, ReadsFixtureAndProducesExpectedListAndSummary) {
    FileJsonReader reader(fixturePath());

    ReadResult result = reader.read();

    ASSERT_TRUE(result.isSuccess());
    ASSERT_EQ(result.records.size(), 3u);

    std::vector<SampleRecord> sorted = MonitoringLogic::sortedBySampleCode(result.records);
    ASSERT_EQ(sorted.size(), 3u);
    EXPECT_EQ(sorted[0].sampleCode, "S-001");
    EXPECT_EQ(sorted[1].sampleCode, "S-002");
    EXPECT_EQ(sorted[2].sampleCode, "S-003");

    SummaryResult summary = MonitoringLogic::computeSummary(result.records);
    EXPECT_EQ(summary.sampleCount, 3u);
    EXPECT_EQ(summary.totalStock, 700);
    EXPECT_EQ(summary.zeroStockCount, 1u);
    ASSERT_TRUE(summary.averageYield.has_value());
    EXPECT_NEAR(*summary.averageYield, 86.0, 1e-9);
}

TEST(CompatibilityTest, RefreshReflectsLatestContentWithoutCaching) {
    std::string original = readFileContent(fixturePath());
    TempJsonFile file(original);

    FileJsonReader reader(file.path());
    ReadResult first = reader.read();
    ASSERT_TRUE(first.isSuccess());
    ASSERT_EQ(first.records.size(), 3u);

    // DummyDataGenerator 등 외부 프로세스가 파일을 갱신한 상황을 흉내낸다.
    file.overwrite(
        R"({"schemaVersion":1,"records":[
        {"id":"x","sampleCode":"S-999","name":"New Sample","avgProcessTime":1.0,"yield":100.0,"stock":5}
    ]})");

    ReadResult second = reader.read();

    ASSERT_TRUE(second.isSuccess());
    ASSERT_EQ(second.records.size(), 1u);
    EXPECT_EQ(second.records[0].sampleCode, "S-999");
}
