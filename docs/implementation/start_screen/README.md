# 시작 화면에서 튜토리얼로 연결

## 사용 방법

본 프로젝트의 /Game/ProjectMorden/Maps/Tests/L_ArenaEntrance_Test를 열고 플레이한다.
제목과 게임 시작 버튼이 표시된다. 버튼을 누르면 화면을 제거하고 기존 튜토리얼 조작과 HUD를 활성화한다. 이후 입구를 통과하면 기존 첫 패링으로 이어진다.

## 구현

- MordenStartScreen: C++ UUserWidget으로 전체 화면 배경·제목·게임 시작 버튼을 구성한다. 클릭을 GameMode.StartTutorial로 전달한다.
- Project_MordenGameMode: MordenTutorialStart 태그가 있는 맵의 첫 실행에서 StartScreen으로 시작한다. 시작 전 HUD는 생성하지 않으며 플레이어 입력과 월드 진행을 정지한다.
- StartTutorial: 시작 화면에서 한 번만 처리한다. 일시정지 해제·화면 제거·Tutorial 전환·HUD 생성·게임 입력과 커서 복원을 처리한다.
- 입구 안에서 시작 버튼을 누르는 경우도 초기 겹침을 다시 확인한다.
- 재도전 옵션 MordenArenaRetry=1이면 시작 화면을 생략하고 아레나의 첫 패링에서 시작한다.
- MordenTutorialStart 태그가 없는 기존 메인·연습 맵은 기존 시작 방식을 유지한다. 기본 맵 설정과 최종 환경 배치는 바꾸지 않았다.
- 현재 화면은 기능 확인용이다. 최종 아트와 컷씬 연결은 별도 작업이다.

## 배치 규칙

최종 맵 연결 때 MordenTutorialStart와 MordenArenaStart 태그의 PlayerStart 및 입구 액터를 함께 배치한다. 지금은 입구 기능 시험 맵에 이 구성이 준비되어 있다.
게임 시작 버튼은 현재 맵의 튜토리얼 조작을 활성화한다. 별도 맵으로 이동하거나 최종 튜토리얼 배치를 추가하지 않는다.

## 검증 자료

Development Editor 빌드, 실제 PIE의 버튼 클릭 델리게이트·시작 화면/조작/HUD/일시정지·튜토리얼·입구·재도전·기존 메인 회귀를 test_play.py에서 검사한다. 최종 결과는 validation.json에 보관한다.
시각 검증 이미지는 preview.png다. 실제 렌더링된 편집기 PIE 화면에서 제목과 버튼이 중앙에 정상 표시되고 한국어가 읽히는 것을 확인했다.

test_play.py는 PythonScriptPlugin과 EditorScriptingUtilities를 활성화한 저장된 별도 편집기 세션에서 py 명령으로 실행한다. 시험 후 편집기가 자동 종료된다. Saved/start_flow_play.json과 Saved/StartScreen.png를 생성한다.

## 첫 패링과 재도전 통합 검사

-TestTutorial 인수를 추가하면 L_Tutorial_Test에서 시작한다. 한 명의 로컬 플레이어로 실행한다. 테스트는 게임 단계를 직접 변경하지 않는다.

1. 시작 버튼을 누르고 튜토리얼 구간을 통과한다. 위치 이동과 충돌 스윕, 점프·앉기 요청, 넝쿨 피해 이벤트를 사용한다.
2. 입장 연출이 끝나면 첫 공격에 대응하지 않는다. 체력 60과 재도전 화면 한 개, HUD 제거, 정상 시간 배율을 확인한다.
3. 화면의 RetryButton 클릭 이벤트로 돌아온다. 아레나 시작 위치, 플레이어 90과 보스 300, 조작과 HUD, 0.4배속을 확인한다.
4. 보스 공격 몽타주 0.95초 지점에서 Enhanced Input에 IA_Parry를 한 프레임 전달한다. 패링 판정 활성화, 피해 없음, 보스 반응, 전투 전환, 정상 배속을 확인한다. 이 시점은 현 임시 동작에 맞춘 검사값이다.
5. 전투 사망을 재현하기 위해 플레이어에게 30씩 세 번 피해 이벤트를 보낸다. 재도전과 첫 패링 성공을 다시 확인한다.

## 보스 처치 및 종료 화면

두 번째 패링에 성공하고 전투 단계로 진입하면 보스에게 치명 피해를 적용한다. HUD 제거와 이동 정지, 기본 2초 암전 대기, WBP_EndScreen 표시 및 중복 호출 방지를 검사한다. Saved/EndingScreen.png를 캡처하고 다시 시작 버튼 이벤트로 첫 패링 복귀를 확인한다. 실제 검 탈취와 엔딩 영상은 추후 연결한다.
