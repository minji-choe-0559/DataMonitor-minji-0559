#include <filesystem>

#include <gtest/gtest.h>

#include "../FileJsonReader.h"
#include "TempJsonFile.h"

namespace {

void expectUnchanged(const TempJsonFile& file, const std::string& originalContent) {
    EXPECT_EQ(file.readRawContent(), originalContent);
}

}  // namespace

TEST(ReadOnlyTest, SuccessfulReadLeavesFileByteForByteUnchanged) {
    std::string content = R"({"schemaVersion":1,"records":[
        {"id":"x","sampleCode":"S-001","name":"Sample A","avgProcessTime":12.5,"yield":97.3,"stock":100}
    ]})";
    TempJsonFile file(content);

    FileJsonReader reader(file.path());
    ReadResult result = reader.read();

    ASSERT_TRUE(result.isSuccess());
    expectUnchanged(file, content);
}

TEST(ReadOnlyTest, MalformedJsonReadLeavesFileUnchanged) {
    std::string content = "{not valid json";
    TempJsonFile file(content);

    FileJsonReader reader(file.path());
    ReadResult result = reader.read();

    EXPECT_EQ(result.status, ReadStatus::MalformedJson);
    expectUnchanged(file, content);
}

TEST(ReadOnlyTest, UnsupportedSchemaVersionReadLeavesFileUnchanged) {
    std::string content = R"({"schemaVersion":2,"records":[]})";
    TempJsonFile file(content);

    FileJsonReader reader(file.path());
    ReadResult result = reader.read();

    EXPECT_EQ(result.status, ReadStatus::UnsupportedSchemaVersion);
    expectUnchanged(file, content);
}

TEST(ReadOnlyTest, InvalidRecordDataReadLeavesFileUnchanged) {
    std::string content = R"({"schemaVersion":1,"records":[{"sampleCode":"S-001"}]})";
    TempJsonFile file(content);

    FileJsonReader reader(file.path());
    ReadResult result = reader.read();

    EXPECT_EQ(result.status, ReadStatus::InvalidRecordData);
    expectUnchanged(file, content);
}

TEST(ReadOnlyTest, MultipleReadsDoNotAccumulateSideEffects) {
    std::string content = R"({"schemaVersion":1,"records":[]})";
    TempJsonFile file(content);
    FileJsonReader reader(file.path());

    for (int i = 0; i < 5; ++i) {
        ReadResult result = reader.read();
        ASSERT_TRUE(result.isSuccess());
    }

    expectUnchanged(file, content);
}

TEST(ReadOnlyTest, FileNotFoundDoesNotCreateFile) {
    std::filesystem::path missing =
        std::filesystem::temp_directory_path() / "datamonitor_readonly_missing.json";
    std::filesystem::remove(missing);

    FileJsonReader reader(missing);
    ReadResult result = reader.read();

    EXPECT_EQ(result.status, ReadStatus::FileNotFound);
    EXPECT_FALSE(std::filesystem::exists(missing));
}
