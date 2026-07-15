#include "JsonValue.h"

#include <stdexcept>

JsonValue::JsonValue() : type_(JsonType::Null) {}

JsonValue::JsonValue(bool value) : type_(JsonType::Boolean), bool_(value) {}

JsonValue::JsonValue(double value) : type_(JsonType::Number), number_(value) {}

JsonValue::JsonValue(std::string value) : type_(JsonType::String), string_(std::move(value)) {}

JsonValue::JsonValue(std::vector<JsonValue> value)
    : type_(JsonType::Array), array_(std::move(value)) {}

JsonValue::JsonValue(std::map<std::string, JsonValue> value)
    : type_(JsonType::Object), object_(std::move(value)) {}

bool JsonValue::asBoolean() const {
    if (!isBoolean()) {
        throw std::logic_error("JsonValue is not a boolean");
    }
    return bool_;
}

double JsonValue::asNumber() const {
    if (!isNumber()) {
        throw std::logic_error("JsonValue is not a number");
    }
    return number_;
}

const std::string& JsonValue::asString() const {
    if (!isString()) {
        throw std::logic_error("JsonValue is not a string");
    }
    return string_;
}

const std::vector<JsonValue>& JsonValue::asArray() const {
    if (!isArray()) {
        throw std::logic_error("JsonValue is not an array");
    }
    return array_;
}

const std::map<std::string, JsonValue>& JsonValue::asObject() const {
    if (!isObject()) {
        throw std::logic_error("JsonValue is not an object");
    }
    return object_;
}

bool JsonValue::contains(const std::string& key) const {
    if (!isObject()) {
        return false;
    }
    return object_.find(key) != object_.end();
}

const JsonValue& JsonValue::at(const std::string& key) const {
    return asObject().at(key);
}
