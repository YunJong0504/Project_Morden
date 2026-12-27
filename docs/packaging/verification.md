# Windows 패키징 검증 (2026-12-27)

## 산출물

- UE 5.7.4 / Win64 Shipping / IoStore + Pak / prerequisites 포함
- 로컬 실행 경로: Saved/packaging/Shipping/Windows/Project_Morden.exe
- Windows 폴더 전체를 유지해 실행한다. 패키징 바이너리는 Git의 Saved 제외 규칙에 따라 로컬에 보관한다.
- 총 3,749,167,938바이트(약 3.75GB, 3.49GiB). 디버깅용 PDB 포함.
- 메인 맵 L_Morden_Main 및 전체 서브레벨 8개 포함. Cook 2,545개, 미처리 0개, 오류 0건, 경고 0건.

## 발견 및 수정

- 에셋 이동 작업의 오래된 Intermediate 모듈 규칙/에셋 레지스트리 캐시로 인해 최초 패키징에서 게임 패키지를 찾지 못했다. 캐시를 분리하고 NoAssetRegistryCache 옵션을 적용해 전체 Cook을 성공시켰다.
- 패키징한 Development 실행 파일에서 첫 반격 이후 보스 등장 배너 타이머 콜백이 자기 자신을 ClearTimer로 해제한 뒤 캡처를 참조하면서 접근 위반이 발생했다. 멤버 함수 기반 타이머로 수정하고 재검증했다.
- BP_BackdropISM의 루트와 ISM 컴포넌트 Mobility를 Static으로 통일했다. L_Arena_Sky와 L_Tutorial_Sky 재로드 및 최종 Cook에서 부착 경고가 사라졌다.

## 실행 검증

| 검증 | 결과 |
| --- | --- |
| Shipping 실행 및 실제 Enter 입력 | 타이틀, 로딩, 캐릭터, 체력바, WASD 안내 렌더링 확인 |
| Development NullRHI 자동 입력 경로 | PASS 148.65초, 플레이어 90, 보스 0, 종료 코드 0 |
| Development PCD3D_SM6 렌더링 포함 자동 입력 경로 (1280x720) | PASS 148.95초, 플레이어 90, 보스 0, 종료 코드 0 |

전체 자동 입력 경로에서 이동, 점프, 앉기, 낙석 구르기, 넝쿨 공격, 보스 등장, 첫 패링, 일반 전투, 강화 찌르기 10회, 승리, 엔딩 입력 제한과 종료 화면을 확인했다. 테스트 목적으로 위치나 체력을 강제로 변경하지 않았다. 테스트 명령은 Shipping에서 컴파일 제외된다. Shipping의 전체 전투를 별도로 수동 플레이하거나 음향 품질/다른 PC 호환성을 검증하지는 않았다.

## 재현 방법

UE 명령 프롬프트 또는 PowerShell에서 프로젝트 경로를 기준으로 실행한다.

```powershell
& 'C:/Program Files/Epic Games/UE_5.7/Engine/Build/BatchFiles/RunUAT.bat' BuildCookRun "-project=$PWD/Project_Morden.uproject" -noP4 -platform=Win64 -clientconfig=Shipping -build -cook -stage -pak -iostore -prereqs -archive "-archivedirectory=$PWD/Saved/packaging/Shipping" -AdditionalCookerOptions=-NoAssetRegistryCache -unattended -utf8output
```

동일 Cook을 사용해 Development 게임 타깃을 빌드하고 Development 대상으로 Stage/Archive한 후 실행 바이너리에 -ExecCmds="Morden.PackageTest,t.MaxFPS 120" 을 전달한다. 렌더링 제외 검증은 -nullrhi -nosound 옵션을 추가한다.
