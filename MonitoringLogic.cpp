#include "MonitoringLogic.h"

#include <algorithm>

namespace MonitoringLogic {

std::vector<SampleRecord> sortedBySampleCode(std::vector<SampleRecord> records) {
    std::stable_sort(records.begin(), records.end(),
                     [](const SampleRecord& lhs, const SampleRecord& rhs) {
                         return lhs.sampleCode < rhs.sampleCode;
                     });
    return records;
}

SummaryResult computeSummary(const std::vector<SampleRecord>& records) {
    SummaryResult summary;
    summary.sampleCount = records.size();

    double yieldSum = 0.0;
    double processTimeSum = 0.0;

    for (const SampleRecord& record : records) {
        summary.totalStock += record.stock;
        if (record.stock == 0) {
            ++summary.zeroStockCount;
        }
        yieldSum += record.yieldRate;
        processTimeSum += record.avgProcessTime;
    }

    if (summary.sampleCount > 0) {
        summary.averageYield = yieldSum / static_cast<double>(summary.sampleCount);
        summary.averageProcessTime = processTimeSum / static_cast<double>(summary.sampleCount);
    }

    return summary;
}

}  // namespace MonitoringLogic
