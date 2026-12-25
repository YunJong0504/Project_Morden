# 폐성터 튜토리얼 진행 검사

본 프로젝트의 ProjectMorden/Maps/Tests/L_Tutorial_Test에서 게임 시작을 누른다. setup.py는 기존 보스 입구 시험 맵을 바탕으로 새 맵을 만들며 대상이 이미 있으면 중단한다.

## 구간 배치

- MordenTutorialStart 태그로 플레이어 시작 위치를 지정한다. 기존 MordenArenaStart는 재시작용으로 유지한다.
- MordenTutorialCheckpoint의 Lesson을 이동 출구 Move, 기둥 너머 Jump, 낮은 통로 끝 Crouch, 낙석 범위 너머 Roll 순으로 배치한다. 각 감지 상자는 통로 폭을 덮도록 조절한다.
- Crouch는 일어서기 전 통로 안에서 감지한다. 점프와 구르기는 목적지 도착 기준이다. 낙석에 맞아도 현재 위치에서 계속한다.
- MordenTutorialRockfall 한 곳과 MordenTutorialVine 한 개를 사용한다. 임시 벽 모양 넝쿨은 일반 공격 두 번으로 제거한다. 기존 입구로 들어가면 안내가 사라진다.
- 네 지점을 모두 배치한 맵에서 사용한다. 지점이 없는 기존 맵은 안내와 입장 제한을 생략한다. 보스 재시작도 안내를 반복하지 않는다.

## 자동 검사

에디터 실행 인수에 -TestTutorial을 추가하고 기존 start_screen/test_play.py를 실행한다. 위치 이동과 충돌 스윕, 점프와 앉기 요청, 낙석 피격 및 넝쿨 피해 이벤트를 사용한다. 실제 키 입력과 검 궤적은 별도 플레이 확인 대상이다. 최종 환경 배치와 낙석 시각 효과는 포함하지 않는다.
