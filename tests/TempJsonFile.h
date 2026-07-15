#pragma once

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

// 테스트마다 독립적인 임시 JSON 파일을 만들고, 소멸 시 정리하는 공용 헬퍼.
// 레포지토리에는 산출물이 남지 않는다(COMMIT_CONVENTION.md "커밋 가능한 상태" 참고).
class TempJsonFile {
   public:
    explicit TempJsonFile(const std::string& content) {
        path_ = std::filesystem::temp_directory_path() /
                ("datamonitor_test_" + std::to_string(reinterpret_cast<std::uintptr_t>(this)) +
                 ".json");
        std::ofstream file(path_, std::ios::binary);
        file << content;
    }

    ~TempJsonFile() {
        std::error_code ec;
        std::filesystem::remove(path_, ec);
    }

    TempJsonFile(const TempJsonFile&) = delete;
    TempJsonFile& operator=(const TempJsonFile&) = delete;

    const std::filesystem::path& path() const {
        return path_;
    }

    // 외부 프로세스가 파일을 갱신하는 상황(Refresh 검증)을 흉내낸다.
    void overwrite(const std::string& content) const {
        std::ofstream file(path_, std::ios::binary | std::ios::trunc);
        file << content;
    }

    std::string readRawContent() const {
        std::ifstream file(path_, std::ios::binary);
        std::ostringstream buffer;
        buffer << file.rdbuf();
        return buffer.str();
    }

   private:
    std::filesystem::path path_;
};
