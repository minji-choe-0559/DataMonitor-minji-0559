# CLAUDE.md — DataMonitor PoC 작업 규칙

이 저장소(`DataMonitor-minji-0559`, 제품 표시명 **DataMonitor**)는 반도체 시료 생산주문관리
시스템의 **데이터 모니터링 Tool PoC**만을 다룬다. 상세 요구사항은 [POC_SPEC.md](POC_SPEC.md),
소비자 관점 저장 계약은 [docs/DATA_CONTRACT.md](docs/DATA_CONTRACT.md), 작업 순서/Step별 완료
조건은 [PLAN.md](PLAN.md), 커밋 메시지 형식은 [COMMIT_CONVENTION.md](COMMIT_CONVENTION.md) 참고.
이 문서는 그중 **Claude가 코드를 작성할 때 지켜야 할 아키텍처 규칙, Git을 다룰 때의 승인 절차,
완료 보고 형식**을 정의하는 것으로 역할을 한정한다.

## 범위

- `sample.json`을 읽어 콘솔에 조회 결과(목록/Summary)를 출력하는 **읽기 전용** 도구만 구현한다.
- Order, ProductionJob, 생산 라인 등 SampleOrderSystem의 나머지 도메인은 다루지 않는다.
- SQLite나 그 밖의 Database를 사용하지 않는다. 오직 JSON 파일만 읽는다.
- Background Thread와 파일 감시(watch) API는 기본 범위에서 제외한다.
- 대화형 Refresh 메뉴는 핵심 범위가 아니다([PLAN.md](PLAN.md) "선택 확장 사항" 참고) — 지금 단계에서
  구현하지 않는다.

## 핵심 아키텍처 규칙

- **계층 분리**: JSON Reader, Monitoring Logic, Formatter, Console Output을 각각 독립된 코드
  단위(파일/클래스/함수)로 분리한다.
- Formatter는 JSON 파싱 라이브러리나 그 타입에 **직접 의존하지 않는다** — Monitoring Logic이 만든
  순수 값 타입(List 결과, Summary 결과)만 입력으로 받는다.
- Summary 계산(전체 수, 총 재고, 평균 수율, 평균 생산시간, 재고 0 Sample 수)은 Console 출력 코드
  안에 넣지 않는다 — Monitoring Logic에서 독립적으로 계산하고 단위 테스트 가능해야 한다.
- Fake Reader 기반 단위 테스트를 허용하고 적극 사용한다(고정 데이터, 빈 데이터, 손상/버전 불일치
  케이스).
- 실제 JSON 파일(DummyDataGenerator가 만든 파일)을 사용하는 통합 테스트를 반드시 포함한다.
- 출력 순서는 [POC_SPEC.md](POC_SPEC.md) 8장의 정렬 정책(`sampleCode` 오름차순)을 항상 따른다.

## 파일 관련 절대 규칙

- **파일 생성 금지**: 대상 JSON 파일이 없다고 해서 새 파일을 만들지 않는다.
- **파일 수정 금지**: 어떤 조회 동작도 대상 JSON 파일에 쓰기 연산을 수행하지 않는다.
- **손상 JSON 복구 금지**: 손상되거나 schemaVersion이 다른 파일을 자동으로 고치거나 빈 데이터로
  초기화하지 않는다 — 명확한 오류로만 보고한다.
- Schema Version 불일치는 반드시 "손상된 JSON"과 구분되는 별도 메시지로 명확히 보고한다.
- **실행 전후 파일 내용이 완전히 동일해야 한다** — 이 조건은 모든 Step의 통합 테스트에서 검증
  대상이다.
- Refresh(재실행 포함)할 때마다 캐시 없이 파일을 처음부터 다시 읽는다.
- 빈 저장소(`records: []`)는 오류가 아니라 정상 상태로 처리한다.
- Thread, 비동기, 파일 감시 등 동시성 관련 기능은 기본 범위에서 제외한다.

## CLI와 경로 규칙

- 기본 데이터 경로는 `data/sample.json`이며, Repository/Solution 루트를 작업 디렉터리로 실행했을
  때의 상대 경로로 취급한다.
- 다른 위치의 파일을 읽어야 할 때만 `--data-file <path>`를 사용하고, 이 값이 있으면 기본값보다
  항상 우선한다.
- 경로는 `std::filesystem::path`로 처리한다.
- 파일이 없거나 열 수 없으면, 사용한 **최종 경로가 포함된** 명확한 오류를 출력한다.

## Git 작업 규칙

### 커밋 수행 가능 범위

- **사용자의 명시적 승인 없이 Commit, Push, Merge, PR 생성을 하지 않는다.** DataPersistence
  저장소처럼 Step 완료를 사전 승인으로 간주하지 않는다 — 매 커밋마다 변경 내역을 요약해 사용자에게
  보여주고, 승인을 받은 뒤에만 실제로 커밋한다.
- 커밋 전 [COMMIT_CONVENTION.md](COMMIT_CONVENTION.md)의 형식/분리 기준/커밋 가능한 상태 조건을
  확인한다.
- 커밋 전 Build, Test(단위 + 통합), Warning, Format 검증 결과를 확인한다.
- staging 전에 서로 다른 목적의 변경이 섞여 있는지 확인하고, 섞여 있으면 목적별로 분리해서
  staging한다.
- 테스트가 생성한 임시 파일은 커밋하지 않는다.

### 금지된 Git 작업

다음 작업은 사용자가 그 자리에서 명시적으로 별도 요청하지 않는 한 수행하지 않는다.

- `git commit`, `git push`, `git merge`, PR 생성(사전 승인 없이는 절대 수행하지 않음)
- 브랜치 생성
- `git commit --amend`
- `rebase`
- `reset`
- force push
- tag 생성
- 원격 저장소 설정 변경(remote add/remove/set-url 등)
- 기존 커밋 히스토리를 다시 쓰는 모든 작업

그 외에도:

- 다른 솔루션이나 다른 Git Repository(`DataPersistence-`, `ConsoleMVC-`, `DummyDataGenerator-`,
  `SampleOrderSystem-` 등)의 변경을 이 저장소의 커밋에 포함하지 않는다.
- `docs/DATA_CONTRACT.md`에 원본 계약 내용을 전체 복사해 붙여넣지 않는다 — 소비자 요약본 원칙을
  유지한다([docs/DATA_CONTRACT.md](docs/DATA_CONTRACT.md) 참고).

## 코드 식별자와 문서 표기 구분

- namespace, 클래스명, 실행 파일명 등 **코드 식별자에는 `minji-0559`를 포함하지 않는다** — 제품
  표시명 `DataMonitor`를 사용한다(예: 실행 파일은 `DataMonitor.exe`).
- Repository 이름이나 경로를 명시해야 하는 문서(README, 커밋 메시지 등)에서만 전체 이름
  `DataMonitor-minji-0559`를 사용한다.

## 완료 보고 형식

각 Step이 완료되면 다음 형식으로 보고한다.

```text
완료한 Step:
주요 변경 사항:
영향받은 계약 또는 인터페이스:
실행한 검증:
검증 결과:
커밋 진행 여부(사용자 승인 대기 중/승인받아 커밋함):
남아 있는 작업:
```
