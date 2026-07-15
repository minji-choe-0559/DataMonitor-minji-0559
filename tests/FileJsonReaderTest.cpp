#include "../FileJsonReader.h"

#include <cstdint>
#include <filesystem>
#include <fstream>

#include <gtest/gtest.h>

namespace {

// 테스트마다 독립적인 임시 파일을 사용하고, 소멸 시 정리한다(레포지토리에 산출물이 남지 않도록).
class TempJsonFile {
   public:
    explicit TempJsonFile(const std::string& content) {
        path_ = std::filesystem::temp_directory_path() /
                ("datamonitor_test_" + std::to_string(reinterpret_cast<std::uintptr_t>(this)) +
                 ".json");
        std::ofstream file(path_, std::ios::binary);
        file << content;
    }

    ~TempJsonFile() {
        std::error_code ec;
        std::filesystem::remove(path_, ec);
    }

    TempJsonFile(const TempJsonFile&) = delete;
    TempJsonFile& operator=(const TempJsonFile&) = delete;

    const std::filesystem::path& path() const {
        return path_;
    }

   private:
    std::filesystem::path path_;
};

}  // namespace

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
