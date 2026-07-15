#include "../FileJsonReader.h"

#include <gtest/gtest.h>

#include "TempJsonFile.h"

TEST(FileJsonReaderTest, ReadsValidFileWithRecords) {
    TempJsonFile file(R"({"schemaVersion":1,"records":[
        {"id":"x","sampleCode":"S-001","name":"Sample A","avgProcessTime":12.5,"yield":97.3,"stock":100}
    ]})");

    FileJsonReader reader(file.path());
    ReadResult result = reader.read();

    ASSERT_TRUE(result.isSuccess());
    ASSERT_EQ(result.records.size(), 1u);
    EXPECT_EQ(result.records[0].sampleCode, "S-001");
    EXPECT_EQ(result.records[0].name, "Sample A");
    EXPECT_DOUBLE_EQ(result.records[0].avgProcessTime, 12.5);
    EXPECT_DOUBLE_EQ(result.records[0].yieldRate, 97.3);
    EXPECT_EQ(result.records[0].stock, 100);
}

TEST(FileJsonReaderTest, ReadsFileWithLeadingUtf8BomTolerantly) {
    TempJsonFile file(
        "\xEF\xBB\xBF"
        R"({"schemaVersion":1,"records":[]})");

    FileJsonReader reader(file.path());
    ReadResult result = reader.read();

    EXPECT_TRUE(result.isSuccess());
}

TEST(FileJsonReaderTest, ReadsEmptyRecordsAsSuccessNotError) {
    TempJsonFile file(R"({"schemaVersion":1,"records":[]})");

    FileJsonReader reader(file.path());
    ReadResult result = reader.read();

    ASSERT_TRUE(result.isSuccess());
    EXPECT_TRUE(result.records.empty());
}

TEST(FileJsonReaderTest, ReportsFileNotFoundWithPathAndDoesNotCreateFile) {
    std::filesystem::path missing =
        std::filesystem::temp_directory_path() / "datamonitor_does_not_exist.json";
    std::filesystem::remove(missing);

    FileJsonReader reader(missing);
    ReadResult result = reader.read();

    EXPECT_EQ(result.status, ReadStatus::FileNotFound);
    EXPECT_EQ(result.path, missing.string());
    EXPECT_FALSE(std::filesystem::exists(missing));
}

TEST(FileJsonReaderTest, ReportsMalformedJson) {
    TempJsonFile file("{not valid json");

    FileJsonReader reader(file.path());
    ReadResult result = reader.read();

    EXPECT_EQ(result.status, ReadStatus::MalformedJson);
}

TEST(FileJsonReaderTest, ReportsUnsupportedSchemaVersionWhenMismatched) {
    TempJsonFile file(R"({"schemaVersion":2,"records":[]})");

    FileJsonReader reader(file.path());
    ReadResult result = reader.read();

    EXPECT_EQ(result.status, ReadStatus::UnsupportedSchemaVersion);
}

TEST(FileJsonReaderTest, ReportsUnsupportedSchemaVersionWhenMissing) {
    TempJsonFile file(R"({"records":[]})");

    FileJsonReader reader(file.path());
    ReadResult result = reader.read();

    EXPECT_EQ(result.status, ReadStatus::UnsupportedSchemaVersion);
}

TEST(FileJsonReaderTest, ReportsLegacyBareArrayRootAsInvalidStructure) {
    TempJsonFile file(R"([{"id":"x"}])");

    FileJsonReader reader(file.path());
    ReadResult result = reader.read();

    EXPECT_EQ(result.status, ReadStatus::InvalidStructure);
}

TEST(FileJsonReaderTest, ReportsMissingRequiredFieldAsInvalidRecordData) {
    TempJsonFile file(R"({"schemaVersion":1,"records":[
        {"id":"x","sampleCode":"S-001","name":"Sample A","avgProcessTime":12.5,"yield":97.3}
    ]})");

    FileJsonReader reader(file.path());
    ReadResult result = reader.read();

    EXPECT_EQ(result.status, ReadStatus::InvalidRecordData);
}
