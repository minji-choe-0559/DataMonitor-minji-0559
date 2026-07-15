#pragma once

#include <string>
#include <vector>

#include "MonitoringLogic.h"
#include "ReadResult.h"
#include "SampleRecord.h"

// Formatter는 JSON 파싱 라이브러리나 그 타입에 직접 의존하지 않는다 — MonitoringLogic이
// 만든 순수 값 타입(SampleRecord/SummaryResult)과 ReadResult만 입력으로 받는다
// (CLAUDE.md "핵심 아키텍처 규칙" 참고).
namespace Formatter {

// sortedRecords는 이미 정렬된 상태로 전달되어야 한다(정렬 자체는 MonitoringLogic 책임).
std::string formatList(const std::vector<SampleRecord>& sortedRecords);

std::string formatSummary(const SummaryResult& summary);

// result.status가 Success가 아닐 때만 호출한다.
std::string formatError(const ReadResult& result);

}  // namespace Formatter
