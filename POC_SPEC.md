# POC_SPEC — DataMonitor 콘솔 데이터 모니터링 도구

## 1. PoC 배경

가상 반도체 회사 "S-Semi"의 반도체 시료 생산주문관리 시스템(SampleOrderSystem) 전체 구현에 앞서,
5개 분리 PoC 중 **데이터 모니터링 Tool** 담당 PoC. `DataPersistence`와 `DummyDataGenerator`가
공유하는 `sample.json`을 읽어, 현재 저장된 데이터 상태를 콘솔에서 조회할 수 있는 읽기 전용 관리자
도구를 검증한다.

- 제품/프로젝트 표시명: **DataMonitor**
- 실제 Repository 및 폴더명: `DataMonitor-minji-0559`

## 2. 검증 목적

JSON 파일(`sample.json`)을 읽어 전체 시료 목록과 최소 Summary(전체 수, 총 재고 등)를 콘솔에 출력할
수 있는지, 그리고 이 과정에서 파일을 절대 수정하지 않는지를 검증한다.

## 3. 검증 가설

- H1: JSON 파일을 다시 읽는 것만으로 최신 저장 상태를 콘솔에서 조회할 수 있다(명령 실행 또는
  Refresh 시점마다 재조회).
- H2: 빈 저장소, 파일 없음, 손상 JSON, schemaVersion 불일치 각각을 사고 없이 구분해서 보고할 수
  있다.
- H3: 조회 동작이 파일 내용에 어떤 영향도 주지 않는다(실행 전후 파일 내용 동일).
- H4: DummyDataGenerator가 만든 실제 JSON 파일을 별도 변환 없이 그대로 조회할 수 있다.

## 4. 포함 범위

- `sample.json`(또는 `--data-file`로 지정한 파일)의 전체 SampleRecord 목록 조회.
- 전체 Record 수, 총 재고 표시(PoC 필수 Summary).
- 평균 수율, 평균 생산시간, 재고 0인 Sample 수(PoC 선택 Summary).
- 빈 저장소, 파일 없음, 손상 JSON, schemaVersion 불일치에 대한 명확한 오류/정상 출력 구분.
- 명령 실행 또는 (선택 확장 시) Refresh 시점마다 파일을 다시 읽는 방식의 "실시간" 조회.
- Fake Reader 기반 단위 테스트 + 실제 JSON 파일 기반 통합 테스트.

## 5. 제외 범위

- Order, ProductionJob, 생산 라인, 출고 처리 등 SampleOrderSystem의 나머지 도메인(모니터링 대상은
  `sample.json`의 SampleRecord로 한정).
- JSON 파일에 대한 어떤 형태의 쓰기/수정/초기화도 하지 않는다.
- SQLite/Database 도입.
- Background Thread, 파일 감시(watch) API.
- 대화형 Refresh 메뉴는 이번 핵심 PoC 범위에 포함하지 않는다 — Step 6 이후 선택 확장 사항([PLAN.md](PLAN.md) "선택 확장 사항" 참고).

## 6. CLI 사용법

```text
DataMonitor \
  --data-file <path> \
  [--list] \
  [--summary]
```

- `--data-file <path>`: 조회할 JSON 파일 경로. **생략 시 기본값은 `data/sample.json`**이며, 이는
  Repository/Solution 루트를 작업 디렉터리로 실행했을 때의 상대 경로다.
- `--list`: 전체 Sample 목록 출력(정렬 정책은 8장 참고).
- `--summary`: Summary(전체 수, 총 재고 등) 출력.
- 둘 다 생략하면 `--list --summary`를 함께 수행한 것과 동일하게 처리한다(최소 하나의 조회 결과는
  항상 보여준다).

```powershell
.\DataMonitor.exe
.\DataMonitor.exe --data-file .\fixtures\sample.json
```

경로 처리 세부 규칙(작업 디렉터리 기준, `std::filesystem::path` 사용, 오류 메시지 형식)은
[README.md](README.md) "CLI와 기본 경로" 절을 따른다.

## 7. List와 Summary 범위

### List

- 표시 필드: `sampleCode`, `name`, `avgProcessTime`, `yield`, `stock`. 내부 식별자 `id`는 표시하지
  않는다.
- 정렬: `sampleCode` 오름차순(문자열 비교, 안정 정렬).
- 레코드가 0건이면 "등록된 시료가 없습니다" 형태의 메시지와 함께 정상 종료(오류 아님).

### Summary — PoC 필수 범위

- 전체 Sample 수.
- 총 재고 수량(모든 레코드의 `stock` 합).

### Summary — 선택 범위

- 평균 수율(`yield`의 평균).
- 평균 생산시간(`avgProcessTime`의 평균).
- 재고가 0인 Sample 수.
- Sample 수가 0인 경우 평균값은 계산하지 않고 "N/A"로 표기한다(0으로 나누기 방지).

## 8. 정렬 정책

- List 출력은 항상 `sampleCode` 오름차순으로 정렬한다.
- 정렬은 Monitoring Logic 계층의 책임이며, Formatter/Console 출력 계층은 이미 정렬된 데이터를
  그대로 출력한다.
- JSON 파일 내 `records` 배열의 원래 저장 순서는 Reader 단계에서 그대로 유지하고, 정렬은 이후
  단계에서만 적용한다.

## 9. Refresh 정책

- 명령을 실행할 때마다(또는 향후 대화형 메뉴에서 Refresh를 선택할 때마다) JSON 파일을 처음부터
  다시 읽는다 — 캐시된 이전 결과를 재사용하지 않는다.
- Background Thread나 파일 시스템 감시(watch) API는 사용하지 않는다.
- 수동 Refresh 메뉴는 핵심 범위가 아니다([PLAN.md](PLAN.md) 참고) — CLI 1회 실행 자체가 곧 1회
  최신 조회다.

## 10. 기능 요구사항 (Functional Requirements)

| ID | 요구사항 |
|---|---|
| MONITOR-FR-001 | `--data-file` 인자로 JSON 파일 경로를 지정할 수 있고, 생략 시 `data/sample.json`을 기본값으로 사용한다 |
| MONITOR-FR-002 | 전체 Sample 목록을 `sampleCode` 오름차순으로 조회할 수 있다 |
| MONITOR-FR-003 | 전체 Record 수를 표시할 수 있다 |
| MONITOR-FR-004 | 총 재고 수량을 표시할 수 있다 |
| MONITOR-FR-005 | 평균 수율, 평균 생산시간, 재고 0인 Sample 수를 선택적으로 표시할 수 있다 |
| MONITOR-FR-006 | 빈 저장소(`records: []`)를 오류 없이 정상 출력한다 |
| MONITOR-FR-007 | 지정된 경로에 파일이 없으면 사용한 최종 경로를 포함한 명확한 오류를 출력한다 |
| MONITOR-FR-008 | 손상된 JSON(파싱 불가 또는 필수 필드 누락)을 명확한 오류로 보고한다 |
| MONITOR-FR-009 | 지원하지 않거나 누락된 schemaVersion을 명확한 오류로 보고한다 |
| MONITOR-FR-010 | DummyDataGenerator가 생성한 실제 JSON 파일을 그대로 조회할 수 있다 |
| MONITOR-FR-011 | 명령을 다시 실행(또는 Refresh)하면 최신 파일 내용을 다시 읽어 반영한다 |
| MONITOR-FR-012 | 실행 전후 JSON 파일의 내용이 완전히 동일하게 유지된다 |

## 11. 비기능 요구사항 (Non-Functional Requirements)

| ID | 요구사항 |
|---|---|
| MONITOR-NFR-001 | DataMonitor는 어떤 경로로도 대상 JSON 파일을 생성/수정/삭제하지 않는다 |
| MONITOR-NFR-002 | Formatter는 JSON 파싱 라이브러리/타입에 직접 의존하지 않는다 |
| MONITOR-NFR-003 | Summary 계산 로직은 Console 출력 코드와 분리되어 독립적으로 테스트 가능하다 |
| MONITOR-NFR-004 | Fake Reader를 이용한 단위 테스트로 List/Summary/오류 케이스를 검증할 수 있다 |
| MONITOR-NFR-005 | DummyDataGenerator가 생성한 실제 JSON 파일에 대한 통합 테스트가 존재한다 |
| MONITOR-NFR-006 | List 출력 순서가 문서(8장)에 정의된 정렬 정책을 항상 만족한다 |
| MONITOR-NFR-007 | Background Thread, 파일 감시 API 등 동시성 기능을 사용하지 않는다 |

## 12. Given / When / Then 인수 조건

- **AC-01 (FR-001)**: Given `--data-file`을 생략했을 때, When 실행하면, Then 작업 디렉터리 기준
  `data/sample.json`을 읽는다.
- **AC-02 (FR-002, NFR-006)**: Given `sampleCode`가 뒤섞인 순서로 저장된 파일일 때, When
  `--list`를 실행하면, Then `sampleCode` 오름차순으로 출력된다.
- **AC-03 (FR-006)**: Given `records: []`인 파일일 때, When `--summary`를 실행하면, Then 전체
  Sample 수 0, 총 재고 0이 오류 없이 출력된다.
- **AC-04 (FR-007)**: Given 지정한 경로에 파일이 존재하지 않을 때, When 실행하면, Then 사용한
  최종 경로가 포함된 "파일 없음" 오류가 출력되고 새 파일은 생성되지 않는다.
- **AC-05 (FR-008)**: Given JSON 문법이 깨진 파일일 때, When 실행하면, Then "손상된 JSON" 오류가
  출력되고 파일 내용은 변경되지 않는다.
- **AC-05b (FR-008)**: Given 레코드에 `sampleCode`/`name`/`avgProcessTime`/`yield`/`stock` 중
  하나라도 누락되거나 타입이 맞지 않는 파일일 때, When 실행하면, Then "손상된 데이터" 오류(손상된
  JSON과는 구분되는 별도 메시지)가 출력되고 부분 출력 없이 파일 내용은 변경되지 않는다.
- **AC-06 (FR-009)**: Given `schemaVersion`이 `2`이거나 누락된 파일일 때, When 실행하면, Then
  "지원하지 않는 schemaVersion" 오류가 출력된다.
- **AC-07 (FR-010)**: Given DummyDataGenerator가 생성한 실제 파일일 때, When `--list --summary`를
  실행하면, Then 별도 변환 없이 목록과 Summary가 정상 출력된다.
- **AC-08 (FR-011)**: Given 이전 실행 이후 파일 내용이 외부에서 변경되었을 때, When 다시 실행하면,
  Then 변경된 최신 내용이 반영되어 출력된다.
- **AC-09 (FR-012, NFR-001)**: Given 임의의 정상 파일일 때, When 실행 전후 파일을 비교하면, Then
  바이트 단위로 완전히 동일하다.

## 13. 실패 조건

- 손상된 JSON을 감지하지 못하고 빈 목록으로 조용히 대체되는 경우.
- 지원하지 않는 schemaVersion을 검증 없이 읽어들이는 경우.
- 실행 후 대상 JSON 파일의 내용이 조금이라도 달라지는 경우(공백/줄바꿈 포함).
- 파일이 없을 때 새 파일을 생성해버리는 경우.
- List 출력 순서가 실행마다 달라지는 경우.
- Formatter가 JSON 라이브러리 타입을 직접 참조하는 경우.

## 14. 성공 기준

- 10~11장의 모든 FR/NFR 항목과 12장의 인수 조건을 만족하는 테스트가 통과한다.
- 단일 Harness 명령으로 Build/Unit Test(Fake Reader 기반)/실제 JSON 통합 테스트/Format/Warning
  검증이 모두 수행된다.
- DummyDataGenerator가 만든 실제 `sample.json`을 대상으로 수동 실행했을 때 목록/Summary가 올바르게
  표시되고, 실행 전후 파일이 동일함을 확인한다.

## 15. PoC 결과 기록 영역

- 실행일: 2026-07-15
- Harness 결과: `msbuild /t:Verify` — FormatCheck(clang-format) + Build(`/W4 /WX`, Debug/Release ×
  x64) + RunTests 전부 통과. 50개 테스트(8개 test suite: MonitoringLogic 6, Formatter 6,
  FakeReaderScenarios 7, JsonParser 9, FileJsonReader 9, CliOptions 5, Compatibility 2,
  ReadOnly 6) 전부 통과.
- 실제 JSON 파일 조회 결과: 실제 exe(`DataMonitor.exe --data-file <fixture>`)로 한글 시료명을
  포함한 fixture를 수동 실행해 List/Summary 출력을 확인(정렬/합계/평균 일치)하고, 존재하지 않는
  경로에 대해 최종 경로가 포함된 오류 메시지를 확인했다. DummyDataGenerator-minji-0559 산출물은
  아직 준비되지 않아, 동일 계약 포맷의 정적 fixture(`tests/fixtures/
  dummy_data_generator_sample.json`)로 CompatibilityTest를 자동화했다(FR-010/FR-011 커버).
- Read-only 결과: `ReadOnlyTest` 6개 — 성공/손상 JSON/schemaVersion 불일치/필수 필드 누락/파일
  없음 각 경로와 반복 읽기에서 파일 내용이 바이트 단위로 불변임을 확인(FR-012, NFR-001).
- 발견된 제한사항:
  - DummyDataGenerator 미비로 실제 산출물 대신 정적 fixture로 호환성 검증(README.md 16장).
  - 자체 구현 JSON 파서는 sample.json 계약 범위로 한정된 최소 구현(서로게이트 쌍 등 전체 JSON
    스펙 미검증).
  - 한글 포함 List 출력은 고정폭 대신 `" | "` 구분자 정렬 방식을 사용(README.md 16장).
  - Win32(x86) 구성은 x64만큼 반복 검증하지 않음.
