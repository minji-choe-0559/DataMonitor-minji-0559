#include "Formatter.h"

#include <iomanip>
#include <sstream>

namespace Formatter {

std::string formatList(const std::vector<SampleRecord>& sortedRecords) {
    std::ostringstream out;

    if (sortedRecords.empty()) {
        out << "등록된 시료가 없습니다.\n";
        return out.str();
    }

    // name에 한글이 섞이면 UTF-8 바이트 수와 터미널 표시 폭이 달라 std::setw 고정폭 정렬이
    // 어긋난다. 폭 계산 없이 구분자로만 열을 나누어 이 문제를 근본적으로 피한다.
    out << "시료 목록 (총 " << sortedRecords.size() << "건)\n";
    out << "sampleCode | name | avgProcessTime | yield | stock\n";

    for (const SampleRecord& record : sortedRecords) {
        out << record.sampleCode << " | " << record.name << " | " << std::fixed
            << std::setprecision(1) << record.avgProcessTime << " | " << record.yieldRate << " | "
            << record.stock << "\n";
    }

    return out.str();
}

std::string formatSummary(const SummaryResult& summary) {
    std::ostringstream out;

    out << "전체 Sample 수: " << summary.sampleCount << "\n";
    out << "총 재고: " << summary.totalStock << " ea\n";

    out << "평균 수율: ";
    if (summary.averageYield.has_value()) {
        out << std::fixed << std::setprecision(1) << *summary.averageYield << "%\n";
    } else {
        out << "N/A\n";
    }

    out << "평균 생산시간: ";
    if (summary.averageProcessTime.has_value()) {
        out << std::fixed << std::setprecision(1) << *summary.averageProcessTime << "분\n";
    } else {
        out << "N/A\n";
    }

    out << "재고 0인 Sample 수: " << summary.zeroStockCount << "\n";

    return out.str();
}

std::string formatError(const ReadResult& result) {
    std::ostringstream out;
    out << "오류: ";

    switch (result.status) {
        case ReadStatus::Success:
            return "";
        case ReadStatus::FileNotFound:
            out << "파일을 찾을 수 없습니다";
            break;
        case ReadStatus::ReadFailure:
            out << "파일을 읽을 수 없습니다";
            break;
        case ReadStatus::MalformedJson:
            out << "손상된 JSON입니다";
            break;
        case ReadStatus::UnsupportedSchemaVersion:
            out << "지원하지 않는 schemaVersion입니다";
            break;
        case ReadStatus::InvalidStructure:
            out << "지원하지 않는 JSON 구조입니다";
            break;
        case ReadStatus::InvalidRecordData:
            out << "손상된 데이터입니다(필수 필드 누락 또는 타입 불일치)";
            break;
    }

    out << " — " << result.path;
    if (!result.detail.empty()) {
        out << " (" << result.detail << ")";
    }
    out << "\n";

    return out.str();
}

}  // namespace Formatter
