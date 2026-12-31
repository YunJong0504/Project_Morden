# 기술 포트폴리오 — 이윤종

## 프로젝트 개요
Unreal Engine 5.7.4, C++ 및 Blueprint를 사용한 2인 3인칭 액션 프로젝트. 담당은 게임플레이 구현, 에셋·연출 통합 및 검증이다.

Unreal Engine으로 게임을 구현한 첫 프로젝트이며, AI를 학습 및 개발 보조 도구로 활용했다. 엔진의 기능과 개발 흐름에 익숙해지는 것을 목표로 C++·Blueprint 구현, 디버깅, 에셋 연동, 패키징 및 검증을 경험했다.

## 구현 사례

| 문제 | 구현 방식 | 검증 |
| --- | --- | --- |
| 공격 중 이동·중복 피해 | 행동 상태와 명중 대상 집합, 몽타주 종료·중단 콜백으로 제어 | [플레이어 상태](../implementation/player_state/README.md) |
| 보스 돌진 벽 관통 및 방향 | 예고 중 플레이어 추적, 직전 방향 고정, 스윕 이동 및 회수·쿨타임 | [돌진 검증](../implementation/boss_dash/README.md) |
| 강화 찌르기 중복 사용 | 패링 반응 시 1회 기회, 사용·만료·중단 처리 | [강화 찌르기](../implementation/thrust/README.md) |
| 컷씬 후 게임 조작 복원 | GameMode 진행 상태, 시퀀스 종료·중단·타임아웃 대체 흐름 | [컷씬 예외 회귀](../release/final_cinematic_fallback_20261231.md) |
| 최종 맵 에셋 덮어쓰기 위험 | 독립 검수본에서 액터 변환을 대조하고 메인에 변경 세 개만 적용 | [최종 수정분](../deliveries/YOONG_20261229/final_patch_connection.md) |
| 패키지 사망 연출 충돌 | 렌더링 중 PSO 준비 완료와 Chaos Cloth 프레임 종료 충돌 근거 확인, 프록시 생성 정책 조정 | [패키지 검증](../release/final_package_verification_20261230.md) |

## 아키텍처

```mermaid
flowchart TD
    Title[타이틀] --> Tutorial[튜토리얼]
    Tutorial --> Intro[보스 입장 및 첫 만남]
    Intro --> Parry[첫 패링]
    Parry --> Combat[보스 전투]
    Parry --> Retry[재도전]
    Combat --> Retry
    Retry --> Parry
    Combat --> Ending[승리 및 엔딩]
    Ending --> Credits[크레딧 및 후일담]
    Credits --> End[종료 화면]
```

플레이어와 보스 C++ 클래스는 행동 상태·판정·피해를 관리한다. GameMode는 게임 단계, 시퀀스, UI와 재도전 전환을 조정한다. 애니메이션, Blueprint와 Niagara는 시각 및 음향 표현과 연결한다.

## 성능 및 검증

VSM 최적화 후 실제 1920×1080에서 Development 자동 입력 전체 258.46초 PASS(144FPS 제한), 일반 전투 평균 143.95FPS, 1% low 119.62FPS. 오디오 활성 60FPS 제한 새 패키지 역시 259.78초 PASS, VSM 큐 경고 0회. 개발 PC Ryzen 7 7800X3D, RTX 5070. 실제 Shipping 실행 시작 및 빌드 확인. 다른 PC와 첫 플레이자 체감은 별도 검수 대상이다.

[최종 입력 로그](../deliveries/YOONG_20261229/final_patch_route.log)

## 영상 및 출처

남융 제공 트레일러 및 게임 카메라 연출 영상은 원본의 영상·음향을 유지한 포트폴리오용 H.264 변환본이다. 실제 플레이 입력 녹화 영상과 구분한다. 게임 실행 파일의 외부 배포는 하지 않는다. 외부 에셋·AI 이용 조건은 [검토 목록](../release/asset_rights_review_20261230.md)에 기록되어 있다. 포트폴리오 공유 범위에 적합한 출처·이용 조건 및 영상 제공자 확인이 필요하다.
