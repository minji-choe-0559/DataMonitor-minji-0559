#pragma once

#include <cstddef>
#include <optional>
#include <vector>

#include "SampleRecord.h"

// POC_SPEC.md 7장의 Summary 범위(필수: 전체 수/총 재고, 선택: 평균 수율/평균 생산시간/재고 0
// Sample 수)를 그대로 담는다. Sample이 0건이면 평균값은 계산하지 않고 nullopt로 표시한다.
struct SummaryResult {
    std::size_t sampleCount = 0;
    long long totalStock = 0;
    std::optional<double> averageYield;
    std::optional<double> averageProcessTime;
    std::size_t zeroStockCount = 0;
};

// Console 출력이나 JSON 파싱과 무관한 순수 계산 로직. Formatter/Console 계층은 이 결과값만
// 소비한다(CLAUDE.md "핵심 아키텍처 규칙" 참고).
namespace MonitoringLogic {

// sampleCode 오름차순(문자열 비교, 안정 정렬)으로 정렬된 사본을 반환한다.
std::vector<SampleRecord> sortedBySampleCode(std::vector<SampleRecord> records);

// 전달된 순서와 무관하게 항상 동일한 Summary를 계산한다.
SummaryResult computeSummary(const std::vector<SampleRecord>& records);

}  // namespace MonitoringLogic
