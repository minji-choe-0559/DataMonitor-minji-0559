# PLAN — DataMonitor PoC 실행 계획

이 문서의 책임은 **Step 1~6의 작업 순서, 각 Step의 완료 조건, 예상 검증 항목, 예상 커밋 단위**를
정의하는 것으로 한정한다. 커밋 메시지 형식, 커밋 분리의 일반 기준, 커밋 전 공통 검증 기준은
[COMMIT_CONVENTION.md](COMMIT_CONVENTION.md)를 따른다. Claude의 Git 수행 권한과 완료 보고 형식은
[CLAUDE.md](CLAUDE.md)를 따른다.

## 커밋 단위 원칙 (요약)

- 기본은 **1 Step = 1 Commit**이다.
- 한 Step 안에 서로 다른 목적의 변경이 섞이면 목적별로 여러 커밋으로 분리한다.
- 매 커밋 전 사용자 승인이 필요하다([CLAUDE.md](CLAUDE.md) "Git 작업 규칙" 참고 — DataPersistence와
  달리 이 저장소는 Step 완료를 사전 승인으로 간주하지 않는다).

---

## Step 1. Contract and Harness

**목표**: DataPersistence 원본 DATA_CONTRACT를 소비자 관점으로 요약하고, 테스트 환경과 계층 경계를
확정한다.

**주요 작업**:
- DATA_CONTRACT Snapshot: `docs/DATA_CONTRACT.md`에 DataMonitor가 읽는 필드/구조/오류 처리만
  요약(이미 작성됨 — 이 Step에서는 실제 구현 착수 전 재확인).
- 테스트 환경: GoogleTest(또는 동등 프레임워크) 연결, 단위 테스트/통합 테스트 프로젝트 분리 여부
  결정.
- Reader Interface: JSON 파일을 읽어 파싱 결과(성공/손상/버전 불일치/파일 없음)를 반환하는 최소
  인터페이스 설계(실 구현과 Fake 구현을 분리할 수 있는 형태).
- Formatter 경계: Formatter가 JSON 파싱 타입에 의존하지 않도록, Monitoring Logic이 만든 순수 값
  타입(List/Summary 결과)만 입력받는 구조로 설계.
- 출력 캡처 방식: 단위 테스트에서 stdout을 캡처해 문자열로 비교하는 방식 확정.

**완료 조건**:
- Reader/Formatter/Monitoring Logic/Console 4개 계층의 인터페이스 경계가 문서 또는 헤더 수준으로
  확정되어 있다.
- 단위 테스트에서 Fake Reader와 Output Capture를 사용할 수 있는 최소 골격이 갖춰져 있다.

**예상 커밋**:
```text
chore(harness): set up test project and verify workflow
docs(contract): summarize consumer-facing data contract
```

---

## Step 2. Monitoring Logic

**목표**: Reader가 반환한 원시 레코드 목록으로부터 List/Summary 계산을 수행하는 순수 로직을
구현한다(파일 I/O, 콘솔 출력과 무관).

**주요 작업**:
- 전체 Record 수 계산.
- 총 재고 계산.
- 빈 저장소(0건) 처리.
- 정렬 정책(`sampleCode` 오름차순, 안정 정렬) 적용.
- Summary 계산(전체 수, 총 재고, 평균 수율, 평균 생산시간, 재고 0인 Sample 수 — 0건일 때 평균은
  "N/A"로 처리).

**완료 조건**:
- Monitoring Logic이 Console 출력 코드나 JSON 파싱 타입에 의존하지 않고 독립적으로 호출/테스트
  가능하다.
- 정렬 정책과 Summary 계산에 대한 단위 테스트가 통과한다.

**예상 커밋**:
```text
feat(monitor): calculate sample count, total stock, and summary
```

---

## Step 3. Fake Reader and Formatter

**목표**: 실제 파일 없이 Fake Reader로 List/Formatter 출력을 검증한다.

**주요 작업**:
- 고정 데이터(정상 레코드 여러 건) 출력 검증.
- 빈 데이터(`records: []`) 출력 검증.
- 잘못된 데이터(Reader가 손상/버전 불일치/파일 없음 결과를 반환하는 경우) 처리 검증.
- 출력 문자열(List 표, Summary 값, 오류 메시지) 검증.

**완료 조건**:
- Fake Reader 기반 테스트가 정상/빈 데이터/오류 3가지 경로를 모두 커버한다.
- Formatter는 JSON 라이브러리에 직접 의존하지 않는다.

**예상 커밋**:
```text
test(summary): add empty and populated data scenarios
feat(monitor): format persisted sample records
```

---

## Step 4. JSON Reader

**목표**: 실제 파일 시스템에서 `sample.json`(또는 `--data-file` 경로)을 읽는 Reader 구현체를
작성한다.

**주요 작업**:
- 실제 파일 읽기(`std::filesystem::path` 기반 경로 처리, 기본값 `data/sample.json`).
- JSON Parsing(손상 감지 포함).
- Schema Version 확인(`1`이 아니면 명확한 오류).
- 파일 없음 처리(새 파일 생성 금지, 사용한 최종 경로 포함한 오류 반환).
- 읽기 실패(권한 등) 처리.

**완료 조건**:
- 실제 파일 기반 Reader가 Fake Reader와 동일한 반환 형태(성공/손상/버전 불일치/파일 없음)를
  제공한다.
- 파일이 없을 때 새 파일을 생성하지 않음을 테스트로 확인한다.

**예상 커밋**:
```text
feat(json): load sample data from json file
```

---

## Step 5. Read-only and Compatibility

**목표**: DummyDataGenerator가 만든 실제 JSON 파일로 통합 테스트를 수행하고, 읽기 전용 불변성을
검증한다.

**주요 작업**:
- DummyDataGenerator 출력 파일 사용(실제 fixture 또는 DummyDataGenerator 실행 결과).
- 목록과 Summary 검증(Fake Reader 기반 기대값과 비교).
- Refresh 후 최신 내용 확인(파일을 외부에서 변경한 뒤 재실행하여 반영 여부 확인).
- 실행 전후 파일 Hash 또는 내용 비교.
- 파일 불변 검증(어떤 코드 경로로도 쓰기 API를 호출하지 않음을 코드 리뷰 + 테스트로 확인).

**완료 조건**:
- 실제 JSON 파일 기반 통합 테스트가 통과한다.
- 실행 전후 파일 내용이 바이트 단위로 동일함을 자동 검증한다.

**예상 커밋**:
```text
test(compatibility): read generated sample data
test(readonly): verify monitor leaves data file unchanged
```

---

## Step 6. Cleanup and Documentation

**목표**: 전체 기능을 통합 검증하고 문서의 미확정 항목(TBD)을 실제 결과로 갱신한다.

**주요 작업**:
- Harness 전체 재실행(Build/Unit Test/통합 테스트/Format/Warning).
- README 예시(CLI 사용법, 실행 결과 예시) 최종 확인.
- POC_SPEC 결과 기록 영역(14장) 갱신.
- 제한사항 정리.

**완료 조건**:
- 단일 verify 명령으로 모든 검증 항목이 통과한다.
- README.md/POC_SPEC.md의 TBD 항목이 실제 결과로 갱신되어 있다.

**예상 커밋**:
```text
docs(monitor): finalize verification and usage documentation
```

---

## 선택 확장 사항 (Step 6 이후)

아래 항목은 이번 핵심 PoC 범위(Step 1~6)에 포함하지 않는다. Step 6 완료 후 데모 편의성이나 반복
조회 UX가 실제로 필요해질 때 별도로 제안·승인 후 진행한다.

### 대화형 Refresh 메뉴

- 현재 설계에서는 다음 시점에 파일을 다시 읽어 자동으로 최신 상태를 반영하므로, 사용자가 별도
  Refresh 명령을 알아야만 최신 상태를 볼 수 있는 구조가 아니다.
  - 프로그램 시작 직후
  - 모니터링 화면(List/Summary) 진입 전
  - 생산라인 또는 생산 큐 조회 전(향후 SampleOrderSystem 본 구현에서 이 도구를 참고할 경우)
  - 재고 조회 전
  - 생산 요청 등록 전(향후 참고 시)
- 따라서 핵심 인수 조건은 "주요 기능 진입 시 자동으로 현재 시각까지 상태를 반영"하는 구조로
  충분하며, 수동 Refresh 메뉴는 필수가 아니다.
- 다만 반복적으로 화면을 새로고침하며 지켜봐야 하는 데모 시나리오가 필요해지면, 대화형 메뉴에
  `[R] Refresh` 같은 선택지를 추가하는 방안을 Step 6 이후 별도 Step으로 제안한다.
- 이번 PoC의 요구사항(POC_SPEC.md)과 테스트 범위에는 포함하지 않는다.
