# DataMonitor-minji-0559

반도체 시료 생산주문관리 시스템(SampleOrderSystem)의 **데이터 모니터링 Tool PoC**.

- 제품/프로젝트 표시명: **DataMonitor**
- 실제 Repository 및 폴더명: `DataMonitor-minji-0559`

`DataPersistence`와 `DummyDataGenerator`가 공유하는 `sample.json`을 읽어, 현재 저장된 데이터
상태(시료 목록, 전체 수, 총 재고 등)를 콘솔에서 조회할 수 있는 **읽기 전용** 관리자 도구다.

## 1. PoC 목적

JSON 파일에 저장된 SampleRecord 데이터를 콘솔에서 조회할 수 있는지, 그리고 이 과정에서 파일을
절대 수정하지 않는지를 검증한다.

## 2. 검증 가설

- JSON 파일을 다시 읽는 것만으로 최신 저장 상태를 콘솔에서 조회할 수 있다.
- 빈 저장소, 파일 없음, 손상 JSON, schemaVersion 불일치를 사고 없이 구분해서 보고할 수 있다.
- 조회 동작이 파일 내용에 어떤 영향도 주지 않는다.
- DummyDataGenerator가 만든 실제 JSON 파일을 별도 변환 없이 그대로 조회할 수 있다.

상세 가설/인수 조건은 [POC_SPEC.md](POC_SPEC.md) 참고.

## 3. 중요 전제

- SQLite나 Database를 사용하지 않는다. JSON 파일만 읽는다.
- `DataPersistence`의 DATA_CONTRACT(Repository: `DataPersistence-minji-0559`, 경로:
  `docs/DATA_CONTRACT.md` — 원격 URL은 아직 확정되지 않음, 확정 시 링크로 교체 예정)가 계약
  원본이다. 이 저장소의 [docs/DATA_CONTRACT.md](docs/DATA_CONTRACT.md)는 그 계약을 소비자 관점에서
  요약한 참조 문서일 뿐, 대체물이 아니다.
- DataMonitor는 JSON 파일을 절대로 수정하지 않는다.
- 실시간 조회는 명령 실행(또는 향후 Refresh) 시점마다 JSON 파일을 다시 읽는 방식으로 구현한다.
- Background Thread와 파일 감시 API는 기본 범위에서 제외한다.

## 4. 사용 중인 JSON 라이브러리

**없음.** DataPersistence와 마찬가지로 외부 JSON 라이브러리를 사용하지 않고, 읽기 전용 최소
파서(`JsonValue`/`JsonParser`)를 직접 구현했다. DataMonitor는 파일을 쓰지 않으므로 직렬화(쓰기)
기능은 포함하지 않는다.

## 5. CLI와 기본 경로

```text
DataMonitor \
  --data-file <path> \
  [--list] \
  [--summary]
```

### 기본 경로 규칙

- `--data-file`을 생략하면 기본값은 `data/sample.json`이며, 이는 **Repository 또는 Solution
  루트를 작업 디렉터리로 실행했을 때**의 상대 경로다.
- Visual Studio에서 디버깅할 때는 프로젝트의 Working Directory를 **Solution 루트**로 설정한다(개별
  `.vcxproj` 폴더 기준이 아님).
- 이 README와 verify 스크립트(Harness)도 동일하게 Solution 루트를 실행 기준으로 삼는다.
- 다른 위치의 파일(예: 테스트 fixture)을 읽어야 할 때만 `--data-file <path>`를 사용한다.
- 명시적으로 `--data-file` 값을 준 경우, 그 값이 기본값보다 항상 우선한다.
- 경로는 `std::filesystem::path`로 처리하며, 상대/절대 경로 모두 허용한다.
- 파일이 없거나 읽을 수 없으면, **실제로 사용한 최종 경로가 포함된** 명확한 오류를 출력한다(예:
  `오류: 파일을 찾을 수 없습니다 — C:\...\data\sample.json`).

### 예시

```powershell
.\DataMonitor.exe
.\DataMonitor.exe --data-file .\fixtures\sample.json
```

`--list`/`--summary`를 모두 생략하면 목록과 Summary를 함께 출력한다.

## 6. List와 Summary

- List: `sampleCode`/`name`/`avgProcessTime`/`yield`/`stock`을 `sampleCode` 오름차순으로 표시한다.
  내부 식별자 `id`는 표시하지 않는다.
- Summary(필수): 전체 Sample 수, 총 재고 수량.
- Summary(선택): 평균 수율, 평균 생산시간, 재고가 0인 Sample 수(Sample 0건일 때 평균은 "N/A").

상세 규칙은 [POC_SPEC.md](POC_SPEC.md) 7~8장 참고.

## 7. 데이터 파일 경로

`data/sample.json` (Repository/Solution 루트 기준 상대 경로, `--data-file`로 override 가능)

## 8. Build 방법

Visual Studio(`.slnx`/`.vcxproj`), MSBuild 기반. NuGet 패키지(gmock)는 최초 1회 복원 필요(Visual
Studio에서 열면 자동 복원되거나, `nuget restore` 사용).

```powershell
msbuild DataMonitor-minji-0559.vcxproj /t:Build /p:Configuration=Debug /p:Platform=x64
```

`Configuration`은 `Debug`/`Release`, `Platform`은 `x64`/`Win32` 모두 지원한다.

## 9. Test 방법

GoogleTest(NuGet `gmock`) 기반. 빌드 후 실행 파일에 `--gtest`로 시작하는 인자를 하나라도 주면
테스트 모드로 동작한다(DataMonitor의 실행 인자 `--data-file`/`--list`/`--summary`와 겹치지 않도록
"인자 존재 여부"가 아니라 "`--gtest` 접두사 존재 여부"로 판별한다).

```powershell
msbuild DataMonitor-minji-0559.vcxproj /t:Build /p:Configuration=Debug /p:Platform=x64
.\x64\Debug\DataMonitor.exe --gtest_color=yes
```

## 10. 전체 Harness 실행 방법

단일 MSBuild 타겟 `Verify`가 FormatCheck(clang-format) + Build(`/W4 /WX`) + RunTests(전체 GoogleTest
스위트)를 순서대로 수행한다.

```powershell
msbuild DataMonitor-minji-0559.vcxproj /t:Verify /p:Configuration=Debug /p:Platform=x64
```

현재 50개 테스트(8개 test suite: MonitoringLogic 6, Formatter 6, FakeReaderScenarios 7,
JsonParser 9, FileJsonReader 9, CliOptions 5, Compatibility 2, ReadOnly 6)가 모두 포함되어
있다. Debug/Release × x64 구성에서 Verify 전체 통과를 확인했다(Win32는 별도로 검증하지 않음).
`ClangFormatExe` 프로퍼티로 clang-format 경로를 재정의할 수 있다(기본값은 VS에 포함된 LLVM
툴체인 경로).

## 11. 실행 방법

```powershell
.\DataMonitor.exe
```

인자 없이 실행하면 `data/sample.json`을 기본 경로로 사용해 목록과 Summary를 함께 출력한다.

## 12. Refresh 시나리오

1. `DummyDataGenerator` 등으로 `data/sample.json`에 레코드를 추가/변경한다.
2. `DataMonitor.exe`를 실행해 현재 상태를 조회한다.
3. 파일을 다시 변경한다.
4. `DataMonitor.exe`를 다시 실행하면 캐시 없이 최신 내용이 반영되어 출력된다.

대화형 Refresh 메뉴는 이번 핵심 범위에 포함하지 않는다 — [PLAN.md](PLAN.md) "선택 확장 사항" 참고.

## 13. JSON 오류 처리

- 파일 내용이 파싱 불가능하거나, `schemaVersion`이 없거나 지원 범위(`1`)를 벗어나거나, 루트 구조가
  object가 아니거나, 필수 필드가 누락된 경우 모두 "손상되었거나 지원하지 않는 파일"로 분류해
  명확한 오류를 출력한다.
- 이 경우 자동으로 빈 데이터로 대체하거나 파일을 수정하지 않는다.

## 14. 읽기 전용 원칙

- DataMonitor는 어떤 경로로도 대상 JSON 파일에 쓰기 연산을 수행하지 않는다.
- 모든 통합 테스트는 실행 전후 파일 내용이 바이트 단위로 동일함을 확인한다.

## 15. 성공 기준

- [POC_SPEC.md](POC_SPEC.md)의 모든 기능/비기능 요구사항과 인수 조건을 만족한다.
- 단일 Harness 명령으로 전 항목이 통과한다.
- 12장의 Refresh 시나리오를 수동으로 재현했을 때 최신 데이터가 반영됨을 확인한다.

## 16. 알려진 제한사항

- DummyDataGenerator-minji-0559가 아직 이 워크스페이스에 준비되지 않아, 호환성 검증(Compatibility
  Test)은 실제 산출물 대신 동일한 v1 계약 포맷의 정적 fixture(`tests/fixtures/
  dummy_data_generator_sample.json`)로 대체했다. DummyDataGenerator가 준비되면 같은 테스트를
  실제 산출물로 재실행해 재확인해야 한다.
- 직접 구현한 JSON 파서는 sample.json 계약 범위(object/array/string/number/bool/null, 기본
  이스케이프, `\uXXXX` 유니코드 이스케이프)만 지원하는 최소 구현이다. 서로게이트 쌍이 필요한
  BMP 밖 유니코드 문자, 매우 큰 숫자 등 JSON 스펙 전체를 검증하지는 않았다.
- List 출력은 한글이 섞인 `name` 필드에서 `std::setw` 고정폭 정렬이 어긋나는 문제가 있어(UTF-8
  바이트 수와 터미널 표시 폭 불일치), 고정폭 대신 `" | "` 구분자 방식으로 표를 구성한다. 컬럼이
  시각적으로 완전히 정렬되지는 않지만 각 필드 경계는 명확하다.
- 대화형 Refresh 메뉴는 이번 PoC 범위에 포함하지 않았다([PLAN.md](PLAN.md) "선택 확장 사항" 참고).
- Win32(x86) 구성은 Debug/Release x64만큼 반복적으로 Verify를 재실행하지는 않았다.

## 17. DataPersistence가 정의한 계약을 따르는 방식

이 저장소는 `DataPersistence-minji-0559`가 정의한 계약의 **소비자**다.

- 동일 경로(`data/sample.json` 기본값), 동일 v1 object 포맷(schemaVersion + records)만 읽는다.
- schemaVersion 불일치/손상 파일을 자동 복구하지 않고 명확한 오류로 보고한다.
- 계약 원본과 이 저장소의 [docs/DATA_CONTRACT.md](docs/DATA_CONTRACT.md)가 다르면 원본이 우선한다.

상세 내용은 [docs/DATA_CONTRACT.md](docs/DATA_CONTRACT.md) 참고.
