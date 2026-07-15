#include "FileJsonReader.h"

#include <fstream>
#include <sstream>
#include <string>

#include "JsonParser.h"

namespace {

bool hasStringField(const JsonValue& object, const std::string& key) {
    return object.contains(key) && object.at(key).isString();
}

bool hasNumberField(const JsonValue& object, const std::string& key) {
    return object.contains(key) && object.at(key).isNumber();
}

}  // namespace

FileJsonReader::FileJsonReader(std::filesystem::path path) : path_(std::move(path)) {}

ReadResult FileJsonReader::read() const {
    ReadResult result;
    result.path = path_.string();

    std::error_code existsError;
    bool exists = std::filesystem::exists(path_, existsError);
    if (existsError || !exists) {
        result.status = ReadStatus::FileNotFound;
        return result;
    }

    std::ifstream file(path_, std::ios::binary);
    if (!file.is_open()) {
        result.status = ReadStatus::ReadFailure;
        return result;
    }

    std::ostringstream buffer;
    buffer << file.rdbuf();
    if (file.bad()) {
        result.status = ReadStatus::ReadFailure;
        return result;
    }

    std::string content = buffer.str();
    // 일부 편집기/도구가 UTF-8 BOM(EF BB BF)을 남길 수 있다. DataPersistence는 BOM 없이 쓰지만,
    // 방어적으로 선두 BOM을 파싱 전에 제거한다(파일 자체는 수정하지 않는다).
    const std::string utf8Bom = "\xEF\xBB\xBF";
    if (content.rfind(utf8Bom, 0) == 0) {
        content.erase(0, utf8Bom.size());
    }

    JsonValue root;
    try {
        root = JsonParser::parse(content);
    } catch (const JsonParseError&) {
        result.status = ReadStatus::MalformedJson;
        return result;
    }

    if (!root.isObject()) {
        // 기존 JSON_CRUD 계열의 bare array 등, object 루트가 아닌 모든 구조를 포함한다.
        result.status = ReadStatus::InvalidStructure;
        return result;
    }

    if (!hasNumberField(root, "schemaVersion")) {
        result.status = ReadStatus::UnsupportedSchemaVersion;
        return result;
    }

    double schemaVersion = root.at("schemaVersion").asNumber();
    if (schemaVersion != 1.0) {
        result.status = ReadStatus::UnsupportedSchemaVersion;
        result.detail = "schemaVersion=" + std::to_string(static_cast<long long>(schemaVersion));
        return result;
    }

    if (!root.contains("records") || !root.at("records").isArray()) {
        result.status = ReadStatus::InvalidStructure;
        return result;
    }

    std::vector<SampleRecord> records;
    const std::vector<JsonValue>& items = root.at("records").asArray();
    for (std::size_t i = 0; i < items.size(); ++i) {
        const JsonValue& item = items[i];
        bool valid = item.isObject() && hasStringField(item, "sampleCode") &&
                     hasStringField(item, "name") && hasNumberField(item, "avgProcessTime") &&
                     hasNumberField(item, "yield") && hasNumberField(item, "stock");
        if (!valid) {
            result.status = ReadStatus::InvalidRecordData;
            result.detail = "records[" + std::to_string(i) + "] 누락된 필드 또는 타입 오류";
            return result;
        }

        SampleRecord record;
        record.sampleCode = item.at("sampleCode").asString();
        record.name = item.at("name").asString();
        record.avgProcessTime = item.at("avgProcessTime").asNumber();
        record.yieldRate = item.at("yield").asNumber();
        record.stock = static_cast<int>(item.at("stock").asNumber());
        records.push_back(std::move(record));
    }

    result.status = ReadStatus::Success;
    result.records = std::move(records);
    return result;
}
