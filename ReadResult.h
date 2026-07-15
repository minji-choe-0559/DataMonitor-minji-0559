#pragma once

#include <string>
#include <vector>

#include "SampleRecord.h"

// JSON Reader가 반환하는 상태. DataMonitor는 어떤 상태에서도 파일을 자동으로 고치거나
// 초기화하지 않으며, 각 상태는 docs/DATA_CONTRACT.md 7장의 오류 분류와 1:1 대응한다.
enum class ReadStatus {
    Success,
    FileNotFound,
    ReadFailure,
    MalformedJson,
    UnsupportedSchemaVersion,
    InvalidStructure,
    InvalidRecordData,
};

struct ReadResult {
    ReadStatus status = ReadStatus::Success;
    std::vector<SampleRecord> records;
    std::string path;    // 오류 메시지에 포함할, 실제로 사용한 최종 경로
    std::string detail;  // 부가 설명(예: 실제 schemaVersion 값, 누락된 필드 이름 등)

    bool isSuccess() const {
        return status == ReadStatus::Success;
    }
};
