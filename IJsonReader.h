#pragma once

#include "ReadResult.h"

// JSON Reader의 최소 경계. 실제 파일 시스템 구현(FileJsonReader)과 테스트용
// Fake 구현(tests/fakes/FakeJsonReader.h)이 동일한 인터페이스를 공유한다.
// Reader는 파일을 읽기만 하며, 어떤 구현체도 대상 파일에 쓰기 연산을 수행하지 않는다.
class IJsonReader {
   public:
    virtual ~IJsonReader() = default;
    virtual ReadResult read() const = 0;
};
