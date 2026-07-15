# COMMIT_CONVENTION

이 문서의 책임은 **모든 커밋에 공통으로 적용되는 메시지 형식, 커밋 분리 기준, 커밋 전 검증 기준**을
정의하는 것으로 한정한다. Step별 작업 순서와 Step별 예상 커밋 단위는 [PLAN.md](PLAN.md)를 따른다.
Claude의 Git 수행 권한/완료 보고 형식은 [CLAUDE.md](CLAUDE.md)를 따른다.

## 형식

```text
type(scope): 요약

[본문 — 필요한 경우에만]
```

- 제목(`type(scope): 요약`)은 공백 포함 **60자 이내**로 작성한다.
- 60자를 넘어가면 요약을 줄이고, 세부 내용은 본문으로 옮긴다.
- 본문은 제목과 빈 줄로 구분한다.

## 1. Atomic Commit 원칙

- 하나의 커밋은 하나의 논리적인 변경 목적만 가져야 한다.
- 관련 없는 변경을 같은 커밋에 섞지 않는다.
- 문서, 테스트, 기능 구현이 독립적으로 검토할 가치가 있으면 분리한다.
- Step 번호를 맞추기 위해 서로 다른 변경을 억지로 합치지 않는다.
- 같은 목적의 작은 변경을 형식적으로 지나치게 쪼개지 않는다.
- 파일 개수가 아니라 변경 목적을 기준으로 커밋을 나눈다.

## 2. 커밋 가능한 상태

커밋 시점에는 가능한 범위에서 다음 조건을 만족해야 한다.

- Build 성공.
- 관련 Unit Test 통과(Fake Reader 기반) 및 관련 통합 테스트 통과(실제 JSON 파일 기반, 해당 Step에서
  다루는 경우).
- Warning-as-error 통과(`/W4 + /WX` 또는 프로젝트에서 확정한 동등 수준).
- Format 검사 통과.
- 임시 디버깅 코드 제거.
- 의도하지 않은 생성 파일과 임시 파일 제외.
- 문서와 구현이 서로 일치.
- 테스트에서 사용하는 임시 파일이 저장소에 남지 않음.
- 테스트가 실제 대상 JSON 파일을 수정하지 않았음을 확인(읽기 전용 원칙).

빌드가 깨지거나 테스트가 실패하는 중간 상태는 원칙적으로 커밋하지 않는다.

## 3. DataMonitor 변경 유형별 분리 기준

다음 변경은 독립적으로 검토할 가치가 있으면 별도 커밋으로 분리한다.

- 소비자 계약 요약 문서(`docs/DATA_CONTRACT.md`).
- Reader 인터페이스와 실제 구현.
- Monitoring Logic(Summary/정렬 계산).
- Formatter(출력 문자열 구성).
- Fake Reader 기반 단위 테스트.
- 실제 JSON 파일 기반 통합 테스트.
- 읽기 전용(파일 불변) 검증 테스트.
- 프로젝트 구조와 빌드 설정 변경.

테스트와 구현을 무조건 분리하도록 강제하지는 않는다 — 리뷰 가능성과 커밋 단독 검증 가능성을
기준으로 판단한다.

## 4. Commit Type 기준

- `docs`: 문서만 변경.
- `test`: 제품 동작 변경 없이 테스트 추가 또는 수정.
- `refactor`: 외부 동작을 바꾸지 않는 구조 개선.
- `feat`: 새로운 조회 동작이나 기능 추가.
- `fix`: 잘못된 조회·표시·오류 처리 동작 수정.
- `chore`: verify 스크립트, 개발 도구, 일반 설정.
- `style`: 동작 변화 없는 포맷 수정.
- `build`: 솔루션, vcxproj, 테스트 프레임워크 연결, 외부 의존성 변경.

## 5. 권장 Scope

| Scope | 의미 |
|---|---|
| `docs` | README/POC_SPEC/PLAN 등 문서 전반 |
| `harness` | 로컬 verify 스크립트/워크플로우 |
| `contract` | `docs/DATA_CONTRACT.md`(소비자 요약본) 변경 |
| `reader` | JSON 파싱 엔진(JsonValue/JsonParser)과 Reader 인터페이스 설계 |
| `json` | 실제 파일 시스템 기반 FileJsonReader 구현과 CliOptions/CLI 연결 |
| `monitor` | Monitoring Logic(정렬, Summary 계산), 또는 특정 하위 scope로 분류하기 애매한 프로젝트 전반의 변경(빌드 스캐폴딩, 문서 초안, Formatter 버그 수정 등 Step 단위 요약 커밋) |
| `formatter` | 콘솔 출력 문자열 구성(Formatter) |
| `cli` | 커맨드라인 인자 파싱, 기본 경로 처리 |
| `summary` | Fake Reader 기반 List/Summary 시나리오 통합 테스트 |
| `readonly` | 파일 불변성(읽기 전용) 검증 |
| `compatibility` | DummyDataGenerator 생성 파일과의 호환성 검증 |

## 6. Commit Body

다음 경우에는 커밋 본문을 작성한다.

- `docs/DATA_CONTRACT.md`가 인용하는 원본 계약 버전/커밋을 갱신할 때(어떤 원본 버전을 기준으로
  했는지 본문에 기록).
- Reader/Formatter 공개 인터페이스 변경.
- 오류 처리 정책 변경(예: 손상 JSON과 schemaVersion 불일치를 구분하는 방식 변경).

## 7. 커밋 전 확인 절차

- `git status`
- `git diff`
- `git diff --staged`
- 프로젝트의 단일 verify 명령
- 테스트용 임시 디렉터리와 파일 정리 여부
- 대상 JSON 파일(fixture 포함)이 테스트 실행 후에도 원본과 동일한지
- `.vs`, 빌드 산출물, 테스트 결과 파일 등이 포함되지 않았는지
- 비밀 정보와 절대 경로가 포함되지 않았는지
- 커밋 전 반드시 사용자 승인을 받았는지([CLAUDE.md](CLAUDE.md) "Git 작업 규칙" 참고)

## 8. 대량 변경 규칙

- 대량 포맷 변경은 기능 변경과 섞지 않는다.
- 파일 이동과 코드 수정은 가능하면 분리한다.
- 테스트 fixture 변경은 관련 테스트 변경과 함께 커밋한다.

## 좋은 Commit 예시

- `docs(contract): import json contract v1 snapshot`
- `test(summary): add empty and populated data scenarios`
- `feat(monitor): calculate sample count and total stock`
- `feat(monitor): format persisted sample records`
- `feat(reader): implement minimal read-only json parser`
- `feat(json): load sample data from json file`
- `test(compatibility): read generated sample data`
- `test(readonly): verify monitor leaves data file unchanged`
- `fix(monitor): report malformed json without modifying file`
