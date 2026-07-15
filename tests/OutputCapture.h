#pragma once

#include <iostream>
#include <sstream>
#include <string>

// 테스트 동안 std::cout을 stringstream으로 리다이렉트해 콘솔 출력 결과를 문자열로
// 캡처하는 RAII 헬퍼. 소멸 시 원래 std::cout 버퍼를 반드시 복원한다.
class OutputCapture {
   public:
    OutputCapture() : originalBuffer_(std::cout.rdbuf(buffer_.rdbuf())) {}

    ~OutputCapture() {
        std::cout.rdbuf(originalBuffer_);
    }

    OutputCapture(const OutputCapture&) = delete;
    OutputCapture& operator=(const OutputCapture&) = delete;

    std::string str() const {
        return buffer_.str();
    }

   private:
    std::ostringstream buffer_;
    std::streambuf* originalBuffer_;
};
