# 보스 입구 진입 기능

## 구현 범위

- MordenArenaEntrance의 TriggerBox가 플레이어만 감지한다.
- Tutorial 단계에서 한 번만 발동해 BossIntro 임시 카메라를 재생하고 FirstParry 및 기존 0.4배 슬로모션으로 전환한다.
- BossIntroDuration 기본값은 2초이며 0초 또는 보스 미배치 시 연출을 생략한다. 최종 영상은 추후 연결한다.
- 진입 후 EntranceBlocker가 Pawn 통행을 막는다. 카메라·Visibility 채널은 무시한다.
- 재도전은 MordenArenaRetry=1 옵션으로 같은 맵을 다시 열고 아레나 시작 지점을 선택한다. 입구 봉쇄도 복원한다.
- 기존 튜토리얼 태그가 없는 맵은 종전처럼 아레나 첫 패링 또는 연습 전투로 시작한다.
- 초기부터 감지 범위 안에 있는 플레이어는 다음 틱에 한 번 확인한다.

## 시험 방법과 배치 규칙

본 프로젝트에서 /Game/ProjectMorden/Maps/Tests/L_ArenaEntrance_Test를 열고 플레이한다.
시작 화면의 게임 시작 버튼을 누르면 튜토리얼 조작이 활성화된다. 튜토리얼 지점 x=-800에서 +X로 이동해 x=0의 입구를 지나면 첫 패링으로 전환된다.
보스는 x=1100에 있으며 기존 BP_MordenBoss_Test를 사용한다.
첫 패링 실패 후 재도전하면 아레나 지점 x=400에서 시작한다.

입구 BP: /Game/ProjectMorden/Blueprints/BP_MordenArenaEntrance_Test.
액터 로컬 +X를 아레나 방향으로 둔다. 감지 상자 전체 크기는 200x400x300cm이고 차단 상자는 로컬 x=-250에 있다. 실제 통로 폭과 위치에 맞춰 각 BoxComponent를 조정한다.
PlayerStartTag는 튜토리얼 MordenTutorialStart, 아레나 MordenArenaStart를 각각 지정한다. 재도전 경로를 위해 두 지점을 함께 배치한다.

## 검증

- Development Editor 빌드 성공.
- NullRHI 편집기의 실제 PIE에서 validation.json의 18개 항목 통과.
- 튜토리얼 생성·보스 대기·입장 후 행동·첫 패링 전환·0.4배 시간·실제 캐릭터 스윕의 퇴장 차단·재진입 무시·일반 속도 복구 확인.
- 실제 맵 재로드로 재도전 첫 패링·아레나 스폰·입구 봉쇄 복원 확인.
- 기존 L_Morden_Main의 첫 패링과 플레이어 스폰 유지 확인. 메인 맵 저장 변경 없음.
- 자동 시험은 렌더링을 끈 상태다. 사용자 화면의 시각적 확인과 전체 전투 완주는 별도다.

## 후속

최종 맵 입구 배치, 안개 시각 연출 및 영상 재생은 후속 작업이다. 현재는 입구에서 첫 패링으로 직접 전환한다. 기존 에셋 교체는 최종본 수령까지 보류한다.

## 검증 재실행

test_play.py를 PythonScriptPlugin과 EditorScriptingUtilities가 활성화된 편집기의 py 명령으로 실행한다. PIE 실행·맵 재시작·기존 메인 검사 후 편집기가 자동 종료되므로 저장된 상태의 별도 편집기 세션에서 실행한다. 결과는 Saved/arena_entrance_play.json에 기록한다.
setup_test_map.py는 최초 생성용이며 기존 시험 맵을 덮어쓰지 않는다. complete_test_map.py는 해당 시험 맵의 복도 벽과 보스를 보완한다.
