#include "JsonParser.h"

#include <cctype>
#include <cstdlib>
#include <map>
#include <string>
#include <vector>

namespace {

class Cursor {
   public:
    explicit Cursor(const std::string& text) : text_(text), pos_(0) {}

    bool atEnd() const {
        return pos_ >= text_.size();
    }

    char peek() const {
        if (atEnd()) {
            throw JsonParseError("예상치 못한 입력 끝");
        }
        return text_[pos_];
    }

    char advance() {
        char c = peek();
        ++pos_;
        return c;
    }

    void expect(char expected) {
        if (atEnd() || text_[pos_] != expected) {
            throw JsonParseError(std::string("'") + expected + "'가 필요합니다");
        }
        ++pos_;
    }

    void skipWhitespace() {
        while (!atEnd() && std::isspace(static_cast<unsigned char>(text_[pos_]))) {
            ++pos_;
        }
    }

    bool startsWith(const std::string& literal) const {
        return text_.compare(pos_, literal.size(), literal) == 0;
    }

    void consumeLiteral(const std::string& literal) {
        if (!startsWith(literal)) {
            throw JsonParseError("잘못된 리터럴입니다");
        }
        pos_ += literal.size();
    }

    std::size_t position() const {
        return pos_;
    }

   private:
    const std::string& text_;
    std::size_t pos_;
};

JsonValue parseValue(Cursor& cursor);

void appendUtf8(std::string& out, unsigned int codePoint) {
    if (codePoint <= 0x7F) {
        out += static_cast<char>(codePoint);
    } else if (codePoint <= 0x7FF) {
        out += static_cast<char>(0xC0 | (codePoint >> 6));
        out += static_cast<char>(0x80 | (codePoint & 0x3F));
    } else {
        out += static_cast<char>(0xE0 | (codePoint >> 12));
        out += static_cast<char>(0x80 | ((codePoint >> 6) & 0x3F));
        out += static_cast<char>(0x80 | (codePoint & 0x3F));
    }
}

unsigned int parseHex4(Cursor& cursor) {
    unsigned int value = 0;
    for (int i = 0; i < 4; ++i) {
        char c = cursor.advance();
        value <<= 4;
        if (c >= '0' && c <= '9') {
            value |= static_cast<unsigned int>(c - '0');
        } else if (c >= 'a' && c <= 'f') {
            value |= static_cast<unsigned int>(c - 'a' + 10);
        } else if (c >= 'A' && c <= 'F') {
            value |= static_cast<unsigned int>(c - 'A' + 10);
        } else {
            throw JsonParseError("잘못된 \\u 이스케이프입니다");
        }
    }
    return value;
}

std::string parseStringLiteral(Cursor& cursor) {
    cursor.expect('"');
    std::string result;
    while (true) {
        char c = cursor.advance();
        if (c == '"') {
            break;
        }
        if (c == '\\') {
            char escaped = cursor.advance();
            switch (escaped) {
                case '"':
                    result += '"';
                    break;
                case '\\':
                    result += '\\';
                    break;
                case '/':
                    result += '/';
                    break;
                case 'b':
                    result += '\b';
                    break;
                case 'f':
                    result += '\f';
                    break;
                case 'n':
                    result += '\n';
                    break;
                case 'r':
                    result += '\r';
                    break;
                case 't':
                    result += '\t';
                    break;
                case 'u':
                    appendUtf8(result, parseHex4(cursor));
                    break;
                default:
                    throw JsonParseError("알 수 없는 이스케이프 문자입니다");
            }
            continue;
        }
        result += c;
    }
    return result;
}

double parseNumberLiteral(Cursor& cursor) {
    std::string token;
    if (!cursor.atEnd() && cursor.peek() == '-') {
        token += cursor.advance();
    }
    if (cursor.atEnd() || !std::isdigit(static_cast<unsigned char>(cursor.peek()))) {
        throw JsonParseError("잘못된 숫자 리터럴입니다");
    }
    while (!cursor.atEnd() && std::isdigit(static_cast<unsigned char>(cursor.peek()))) {
        token += cursor.advance();
    }
    if (!cursor.atEnd() && cursor.peek() == '.') {
        token += cursor.advance();
        if (cursor.atEnd() || !std::isdigit(static_cast<unsigned char>(cursor.peek()))) {
            throw JsonParseError("잘못된 숫자 리터럴입니다");
        }
        while (!cursor.atEnd() && std::isdigit(static_cast<unsigned char>(cursor.peek()))) {
            token += cursor.advance();
        }
    }
    if (!cursor.atEnd() && (cursor.peek() == 'e' || cursor.peek() == 'E')) {
        token += cursor.advance();
        if (!cursor.atEnd() && (cursor.peek() == '+' || cursor.peek() == '-')) {
            token += cursor.advance();
        }
        if (cursor.atEnd() || !std::isdigit(static_cast<unsigned char>(cursor.peek()))) {
            throw JsonParseError("잘못된 숫자 리터럴입니다");
        }
        while (!cursor.atEnd() && std::isdigit(static_cast<unsigned char>(cursor.peek()))) {
            token += cursor.advance();
        }
    }
    return std::strtod(token.c_str(), nullptr);
}

std::vector<JsonValue> parseArrayLiteral(Cursor& cursor) {
    cursor.expect('[');
    std::vector<JsonValue> values;
    cursor.skipWhitespace();
    if (!cursor.atEnd() && cursor.peek() == ']') {
        cursor.advance();
        return values;
    }
    while (true) {
        cursor.skipWhitespace();
        values.push_back(parseValue(cursor));
        cursor.skipWhitespace();
        char next = cursor.advance();
        if (next == ']') {
            break;
        }
        if (next != ',') {
            throw JsonParseError("배열에서 ',' 또는 ']'가 필요합니다");
        }
    }
    return values;
}

std::map<std::string, JsonValue> parseObjectLiteral(Cursor& cursor) {
    cursor.expect('{');
    std::map<std::string, JsonValue> members;
    cursor.skipWhitespace();
    if (!cursor.atEnd() && cursor.peek() == '}') {
        cursor.advance();
        return members;
    }
    while (true) {
        cursor.skipWhitespace();
        std::string key = parseStringLiteral(cursor);
        cursor.skipWhitespace();
        cursor.expect(':');
        cursor.skipWhitespace();
        members.emplace(std::move(key), parseValue(cursor));
        cursor.skipWhitespace();
        char next = cursor.advance();
        if (next == '}') {
            break;
        }
        if (next != ',') {
            throw JsonParseError("객체에서 ',' 또는 '}'가 필요합니다");
        }
    }
    return members;
}

JsonValue parseValue(Cursor& cursor) {
    cursor.skipWhitespace();
    if (cursor.atEnd()) {
        throw JsonParseError("예상치 못한 입력 끝");
    }

    char c = cursor.peek();
    if (c == '{') {
        return JsonValue(parseObjectLiteral(cursor));
    }
    if (c == '[') {
        return JsonValue(parseArrayLiteral(cursor));
    }
    if (c == '"') {
        return JsonValue(parseStringLiteral(cursor));
    }
    if (c == 't') {
        cursor.consumeLiteral("true");
        return JsonValue(true);
    }
    if (c == 'f') {
        cursor.consumeLiteral("false");
        return JsonValue(false);
    }
    if (c == 'n') {
        cursor.consumeLiteral("null");
        return JsonValue();
    }
    if (c == '-' || std::isdigit(static_cast<unsigned char>(c))) {
        return JsonValue(parseNumberLiteral(cursor));
    }
    throw JsonParseError("알 수 없는 JSON 값입니다");
}

}  // namespace

namespace JsonParser {

JsonValue parse(const std::string& text) {
    Cursor cursor(text);
    JsonValue value = parseValue(cursor);
    cursor.skipWhitespace();
    if (!cursor.atEnd()) {
        throw JsonParseError("최상위 JSON 값 뒤에 남는 내용이 있습니다");
    }
    return value;
}

}  // namespace JsonParser
