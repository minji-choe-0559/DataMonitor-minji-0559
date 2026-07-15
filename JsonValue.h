#pragma once

#include <map>
#include <string>
#include <vector>

enum class JsonType {
    Null,
    Boolean,
    Number,
    String,
    Array,
    Object,
};

// 읽기 전용 최소 JSON 값 트리. DataMonitor는 sample.json을 읽기만 하므로 직렬화(쓰기) 기능은
// 포함하지 않는다(NFR-001 "어떤 경로로도 파일을 수정하지 않는다"와 일관).
class JsonValue {
   public:
    JsonValue();
    explicit JsonValue(bool value);
    explicit JsonValue(double value);
    explicit JsonValue(std::string value);
    explicit JsonValue(std::vector<JsonValue> value);
    explicit JsonValue(std::map<std::string, JsonValue> value);

    JsonType type() const {
        return type_;
    }
    bool isNull() const {
        return type_ == JsonType::Null;
    }
    bool isBoolean() const {
        return type_ == JsonType::Boolean;
    }
    bool isNumber() const {
        return type_ == JsonType::Number;
    }
    bool isString() const {
        return type_ == JsonType::String;
    }
    bool isArray() const {
        return type_ == JsonType::Array;
    }
    bool isObject() const {
        return type_ == JsonType::Object;
    }

    // 타입이 맞지 않으면 std::logic_error를 던진다 — 호출자는 항상 is*() 확인 후 접근해야 한다.
    bool asBoolean() const;
    double asNumber() const;
    const std::string& asString() const;
    const std::vector<JsonValue>& asArray() const;
    const std::map<std::string, JsonValue>& asObject() const;

    // Object가 아니면 항상 false.
    bool contains(const std::string& key) const;
    // Object가 아니거나 키가 없으면 std::out_of_range를 던진다.
    const JsonValue& at(const std::string& key) const;

   private:
    JsonType type_ = JsonType::Null;
    bool bool_ = false;
    double number_ = 0.0;
    std::string string_;
    std::vector<JsonValue> array_;
    std::map<std::string, JsonValue> object_;
};
