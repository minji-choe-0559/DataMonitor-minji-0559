#include "../JsonParser.h"

#include <gtest/gtest.h>

TEST(JsonParserTest, ParsesValidObjectWithRecordsArray) {
    JsonValue root = JsonParser::parse(R"({
        "schemaVersion": 1,
        "records": [
            {"id": "0f8", "sampleCode": "S-001", "name": "Sample A",
             "avgProcessTime": 12.5, "yield": 97.3, "stock": 100}
        ]
    })");

    ASSERT_TRUE(root.isObject());
    ASSERT_TRUE(root.contains("schemaVersion"));
    EXPECT_DOUBLE_EQ(root.at("schemaVersion").asNumber(), 1.0);

    ASSERT_TRUE(root.contains("records"));
    ASSERT_TRUE(root.at("records").isArray());
    const std::vector<JsonValue>& records = root.at("records").asArray();
    ASSERT_EQ(records.size(), 1u);
    EXPECT_EQ(records[0].at("sampleCode").asString(), "S-001");
    EXPECT_EQ(records[0].at("name").asString(), "Sample A");
    EXPECT_DOUBLE_EQ(records[0].at("stock").asNumber(), 100.0);
}

TEST(JsonParserTest, ParsesEmptyRecordsArray) {
    JsonValue root = JsonParser::parse(R"({"schemaVersion": 1, "records": []})");

    ASSERT_TRUE(root.at("records").isArray());
    EXPECT_TRUE(root.at("records").asArray().empty());
}

TEST(JsonParserTest, ParsesUnicodeEscapeInString) {
    JsonValue value = JsonParser::parse(R"("한글")");

    ASSERT_TRUE(value.isString());
    EXPECT_EQ(value.asString(), "한글");
}

TEST(JsonParserTest, ParsesNegativeAndFractionalNumbers) {
    JsonValue value = JsonParser::parse("-12.5");

    ASSERT_TRUE(value.isNumber());
    EXPECT_DOUBLE_EQ(value.asNumber(), -12.5);
}

TEST(JsonParserTest, ThrowsOnTrailingGarbageAfterTopLevelValue) {
    EXPECT_THROW(JsonParser::parse("{}garbage"), JsonParseError);
}

TEST(JsonParserTest, ThrowsOnUnterminatedObject) {
    EXPECT_THROW(JsonParser::parse(R"({"schemaVersion": 1)"), JsonParseError);
}

TEST(JsonParserTest, ThrowsOnMissingCommaBetweenMembers) {
    EXPECT_THROW(JsonParser::parse(R"({"a": 1 "b": 2})"), JsonParseError);
}

TEST(JsonParserTest, ThrowsOnEmptyInput) {
    EXPECT_THROW(JsonParser::parse(""), JsonParseError);
}

TEST(JsonParserTest, ThrowsOnUnquotedKey) {
    EXPECT_THROW(JsonParser::parse(R"({schemaVersion: 1})"), JsonParseError);
}
