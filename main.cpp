#include <gtest/gtest.h>

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <iostream>
#include <string_view>

#include "CliOptions.h"
#include "FileJsonReader.h"
#include "Formatter.h"
#include "MonitoringLogic.h"

namespace {

// Visual Studio의 GoogleTest 어댑터(Test Explorer)는 --gtest_list_tests 같은 자체 플래그로
// 실행 파일을 호출한다. DataMonitor의 실행 인자(--data-file/--list/--summary)와 겹치지 않도록,
// "인자 존재 여부"가 아니라 "--gtest로 시작하는 인자 존재 여부"로 테스트 모드를 판별한다.
bool isTestRun(int argc, char** argv) {
    for (int i = 1; i < argc; ++i) {
        if (std::string_view(argv[i]).rfind("--gtest", 0) == 0) {
            return true;
        }
    }
    return false;
}

int runCli(int argc, char** argv) {
    CliOptions options = parseCliOptions(argc, argv);

    FileJsonReader reader(options.dataFile);
    ReadResult result = reader.read();

    if (!result.isSuccess()) {
        std::cout << Formatter::formatError(result);
        return 1;
    }

    if (options.showList) {
        std::vector<SampleRecord> sorted = MonitoringLogic::sortedBySampleCode(result.records);
        std::cout << Formatter::formatList(sorted);
    }
    if (options.showSummary) {
        SummaryResult summary = MonitoringLogic::computeSummary(result.records);
        std::cout << Formatter::formatSummary(summary);
    }

    return 0;
}

}  // namespace

int main(int argc, char** argv) {
    // 소스 파일은 /utf-8로 컴파일되어 한글 리터럴이 UTF-8 바이트로 실행 파일에 들어간다. 콘솔의
    // 기본 코드페이지(한국어 Windows에서는 CP949)와 맞지 않으면 출력이 깨지므로, 콘솔 입출력
    // 코드페이지를 UTF-8(65001)로 맞춘다.
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    if (isTestRun(argc, argv)) {
        ::testing::InitGoogleTest(&argc, argv);
        return RUN_ALL_TESTS();
    }

    return runCli(argc, argv);
}
