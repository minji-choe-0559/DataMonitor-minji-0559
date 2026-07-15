#pragma once

#include <filesystem>

// README.md "CLI와 기본 경로" 절에 정의된 규칙을 그대로 구현한다: 기본값은 Repository/Solution
// 루트 기준 상대 경로 data/sample.json이며, --data-file이 있으면 항상 그 값이 우선한다.
struct CliOptions {
    std::filesystem::path dataFile = "data/sample.json";
    bool showList = false;
    bool showSummary = false;
};

// --list/--summary를 모두 생략하면 두 값을 모두 true로 채운 뒤 반환한다(POC_SPEC.md 6장).
CliOptions parseCliOptions(int argc, char** argv);
