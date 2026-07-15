#pragma once

#include <stdexcept>
#include <string>

#include "JsonValue.h"

// JSON 문법이 깨졌을 때(파싱 불가) 던지는 예외. schemaVersion/구조/필드 검증은
// FileJsonReader의 책임이며, 이 예외는 순수 문법 오류에만 사용한다.
class JsonParseError : public std::runtime_error {
   public:
    explicit JsonParseError(const std::string& message) : std::runtime_error(message) {}
};

namespace JsonParser {

// 유효하지 않은 JSON 문법이면 JsonParseError를 던진다. 최상위 값 뒤에 남는 문자가 있어도
// 오류로 처리한다(전체 텍스트가 하나의 JSON 값이어야 함).
JsonValue parse(const std::string& text);

}  // namespace JsonParser
