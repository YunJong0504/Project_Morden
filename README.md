# Project : Morden

**박성철 vs Morden** · Unreal Engine 5.7.4 · C++ / Blueprint · 2인 협업 프로젝트

![실행본 타이틀](docs/portfolio/media/StartScreen.png)

폐성터를 탐험하며 조작을 익히고, 마지막 왕 모르덴과 패링 중심의 결투를 벌이는 3인칭 근접 액션 게임이다. 튜토리얼부터 첫 만남, 보스 전투, 엔딩과 크레딧까지 하나의 게임 흐름으로 구현했다.

이윤종의 첫 Unreal Engine 개발 프로젝트로, AI를 학습 및 개발 보조 도구로 활용하여 엔진에 익숙해지고 C++·Blueprint 기반 게임 구현 과정을 경험하는 것을 목표로 진행했다. 기능 구현, 에셋 통합, 문제 해결과 테스트를 통해 언리얼 엔진의 개발 흐름을 익혔다.

## 영상

| 트레일러 · 38초 | 게임 카메라 연출 · 1분 32초 |
| --- | --- |
| [![트레일러](docs/portfolio/media/morden-trailer.jpg)](docs/portfolio/media/morden-trailer.mp4) | [![게임 카메라](docs/portfolio/media/morden-camera-demo.jpg)](docs/portfolio/media/morden-camera-demo.mp4) |
| [영상 보기](docs/portfolio/media/morden-trailer.mp4) | [영상 보기](docs/portfolio/media/morden-camera-demo.mp4) |

남융 제작·제공 영상. 게임 카메라 연출 영상은 완성된 동작을 연출해 촬영한 영상이다. 아래 스크린샷과 검증 기록은 실제 본 프로젝트 실행 결과다.

## 담당 및 구현

| 담당 | 기여 |
| --- | --- |
| 이윤종 | C++ 게임플레이 구현, Blueprint 연결, 전투 상태와 판정, 튜토리얼, 컷씬 및 UI 연결, 에셋 통합, 빌드 및 회귀 테스트 |
| 남융 | 환경·캐릭터·무기 모델, 애니메이션, 컷씬, UI 및 음향·시각 효과 제작, 영상 제작 |
| 공동 | 전투 기획, 사양 결정, 게임 플레이와 연출 조정 |

### 주요 기능

- **행동 상태 관리** — 이동, 공격, 패링, 구르기, 피격, 사망 사이의 입력 제한과 종료·중단 복구.
- **전투 판정** — 검 궤적과 타격 구간, 중복 피해 방지, 패링 성공 시 강화 찌르기 1회, 히트스톱, 구르기 무적.
- **보스 AI** — 평타, 9.2m 돌진, 추적 예고와 방향 확정, 회수 및 충돌 대응.
- **튜토리얼** — 이동, 점프, 앉기, 낙석 회피, 넝쿨 제거, 보스 입장.
- **전체 게임 흐름** — 타이틀, 첫 만남 시퀀스, 0.4배속 첫 패링, 전투, 사망 및 재도전, 엔딩·크레딧·후일담.
- **프레젠테이션** — 최신 캐릭터 및 천 시뮬레이션, 애니메이션 노티파이, Niagara, 공간 음향 및 음악.

## 실제 게임 화면

![폐성터 튜토리얼](docs/portfolio/media/Tutorial.png)

![모르덴 전투](docs/portfolio/media/Combat.png)

![엔딩 컷씬](docs/portfolio/media/Cinematic.png)

## 코드 및 검증

| 영역 | 구현 |
| --- | --- |
| 플레이어 상태·전투 | [Project_MordenCharacter.cpp](Source/Project_Morden/Project_MordenCharacter.cpp) |
| 보스 상태·돌진 | [MordenBossCharacter.cpp](Source/Project_Morden/MordenBossCharacter.cpp) |
| 전체 진행 및 컷씬 | [Project_MordenGameMode.cpp](Source/Project_Morden/Project_MordenGameMode.cpp) |
| 애니메이션 및 천 | [MordenMotion.cpp](Source/Project_Morden/MordenMotion.cpp) |
| 튜토리얼 낙석 | [MordenTutorialRockfall.cpp](Source/Project_Morden/MordenTutorialRockfall.cpp) |
| 패키지 실제 입력 회귀 시험 | [MordenPackageTest.cpp](Source/Project_Morden/MordenPackageTest.cpp) |

[최종 게임 기획서 (Notion)](https://app.notion.com/p/447358635faf8190b37bd27f2c7b46f2) · [기술 포트폴리오](docs/portfolio/TECHNICAL_PORTFOLIO.md) · [최종 QA 및 최적화](docs/portfolio/FINAL_QA.md) · [최종 맵 수정 및 검증](docs/deliveries/YOONG_20261229/final_patch_connection.md) · [실제 해상도·포커스 검증](docs/release/final_resolution_focus_20261231.md)

**제작 상태** — 완성 프로젝트의 로컬 실행본 및 개발 기록을 포트폴리오용으로 정리한다. 게임 출시 및 실행 파일 공개 배포 계획은 없다.
