#pragma once

#include <utility>

#include "../../IJsonReader.h"

// 고정된 ReadResult를 반환하는 테스트 전용 Fake Reader. 실제 파일 시스템에 접근하지 않으며,
// 정상/빈 데이터/각종 오류 상태를 결정적으로 재현하는 데 사용한다.
class FakeJsonReader : public IJsonReader {
   public:
    explicit FakeJsonReader(ReadResult result) : result_(std::move(result)) {}

    ReadResult read() const override {
        return result_;
    }

   private:
    ReadResult result_;
};
