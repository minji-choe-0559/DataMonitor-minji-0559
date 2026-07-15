#pragma once

#include <string>

// DataMonitor가 표시하는 SampleRecord 필드만 담는다(내부 식별자 id는 표시 대상이 아니므로
// 이 구조체에 포함하지 않는다 — docs/DATA_CONTRACT.md 4장 참고).
struct SampleRecord {
    std::string sampleCode;
    std::string name;
    double avgProcessTime = 0.0;
    double yieldRate = 0.0;
    int stock = 0;
};
