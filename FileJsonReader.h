#pragma once

#include <filesystem>

#include "IJsonReader.h"

// 실제 파일 시스템에서 JSON 파일을 읽는 Reader. 어떤 경로로도 대상 파일에 쓰기 연산을 수행하지
// 않는다(CLAUDE.md "파일 관련 절대 규칙" 참고).
class FileJsonReader : public IJsonReader {
   public:
    explicit FileJsonReader(std::filesystem::path path);

    ReadResult read() const override;

   private:
    std::filesystem::path path_;
};
