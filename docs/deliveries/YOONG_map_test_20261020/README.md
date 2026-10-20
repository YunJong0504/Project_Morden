# YOONG 맵 에셋 시험 전달 (WIP)

- 이름: `YOONG_map_test_20261020` — **시험 전달, 완성본 아님(WIP)**. 버전 표기 `0.0.0-test` (정식 첫 전달은 `v0.1.0`)
- 보낸 사람: 남융 · 날짜 2026-10-20
- 엔진: **Unreal Engine 5.7.4** (빌드 `5.7.4-51494982`, 양쪽 동일로 확인됨)
- 근거 커밋: 남융 `YOONG` 저장소 `924480bd04bb91a9a732b677333a8e96d6288946` (저장된 마지막 커밋 기준. 에디터에서 작업 중인 미커밋 변경은 들어 있지 않음)
- 에셋 경로: 모두 `/Game/YOONG/...` — 이윤종 프로젝트의 기존 에셋과 겹치지 않도록 고유 폴더를 쓴다.

## 1. 이 묶음에 든 것

| 위치 | 내용 |
|---|---|
| `Content/YOONG/` | 맵 에셋 본체 (155 패키지, 약 729 MB). 아래 "레벨 구성" 참고 |
| `OPTIONAL_Epic_Mannequins/Content/Characters/Mannequins/` | **선택.** Epic 서드퍼슨 템플릿의 마네킹 24 패키지(약 83 MB). 아레나 레벨에 놓인 임시 캐릭터 자리표시(`BP_Player_M1a`, `BP_Morden_M1a`)가 참조한다. 프로젝트에 이미 `Content/Characters/Mannequins`가 있으면 쓰지 않아도 된다 |
| `CONFIG_NOTES.md` | 우리 렌더·입력·맵 설정과 "받는 쪽도 맞춰 달라"는 항목 (ini 값 표) |
| `config_copies/` | 우리 `DefaultEngine.ini`, `DefaultGame.ini`, `DefaultInput.ini` 사본 (참고용, **덮어쓰지 말 것**) |
| `MANIFEST.json` | 파일 목록(경로·크기·sha256), 커밋, 필요 플러그인, 외부 참조, 제외 목록 |
| `LICENSES.md` | 들어 있는 외부 자료의 출처·라이선스 |

### 레벨 구성 (`Content/YOONG/Maps/`)

| 레벨 | 역할 |
|---|---|
| **`L_Main`** | **시작 레벨.** 내용이 비어 있는 상위(persistent) 레벨이고, 아래 4개를 하위 레벨로 항상 불러온다 |
| `L_Env_Sky` | 하늘(HDRI 구)·조명·안개 (남융이 한 번에 넘기기로 한 부분) |
| `L_Arena_Art` | 아레나 미술(영묘, 석상, 묘, 아케이드, 바닥 슬랩, 녹 데칼, 촛불) + 임시 캐릭터 자리표시 |
| `L_Arena_Blockout` | 아레나 블록아웃(충돌, 임시 가림막). 비어 보이는 것이 정상일 수 있음 |
| `L_Tutorial_Blockout` | 튜토리얼 구역 블록아웃 |
| `L_MaterialBoard` | 재질 견본 보드(시험용). `L_Main`에는 연결돼 있지 않고 따로 열어야 한다 |

하위 레벨은 모두 오프셋 0,0,0 이다. 좌표 확인용 3점은 아레나 바닥 중심 (0, 0, 0), 영묘 입구 `SM_Arena_Mausoleum_Portal` (3000, 0, 90), 안개문 문설주 `SouthGate_Jamb_W/E` (-3138, ±385, 600) 이다.

### 일부러 뺀 것

- `Characters/` 중 평가 합격 전인 캐릭터·동작(박성철·모르덴 파일럿 등 38 패키지). 단, 아레나 레벨이 놓아 둔 임시 자리표시 4 패키지(`Boss/BP_Morden_M1a`, `Player/BP_Player_M1a`, `Shared/SKM_M1a_Mannequin`, `Weapons/SM_Sword_Temp_Player`)는 레벨이 참조해서 넣었다.
- `Cinematics/`(애니매틱 시퀀스 26 패키지): 어느 레벨도 참조하지 않음.
- `Props/Swords/`(12), `_Test/`(3), `_Debug/`(1): 어느 레벨도 참조하지 않음 / 시험용.
- 레벨에서 쓰이지 않는 옛 텍스처 버전(`Kit/Textures/kit_v04`, `kit_v05`, `kit_v06b*` 등), 안 쓰는 석상 텍스처, 안 쓰는 하늘 HDRI 2종: 54 패키지, 약 991 MB. 필요하면 말해 달라, 다시 묶어 줄 수 있다.
- 자세한 제외 목록: `MANIFEST.json`의 `excluded`.

## 2. 설치 방법

1. **UE 에디터를 끈다.**
2. 프로젝트에 이미 `Content/YOONG`가 있으면 폴더 이름을 바꿔 백업한다(예: `YOONG_old`). 에디터 밖(탐색기)에서 옮긴다.
3. zip을 풀어 `Content/YOONG` 폴더를 **프로젝트의 `Content/` 아래에** 넣는다. 결과 경로가 `<프로젝트>/Content/YOONG/Maps/L_Main.umap` 이어야 한다. 덮어쓰기 병합이 아니라 폴더째 교체가 원칙이다.
4. (선택) 프로젝트에 `Content/Characters/Mannequins`가 없다면 `OPTIONAL_Epic_Mannequins/Content/Characters`를 프로젝트 `Content/` 아래에 복사한다. 있으면 건너뛴다.
5. (권장) `MANIFEST.json`의 sha256과 대조한다. PowerShell 예: `Get-FileHash -Algorithm SHA256 Content\YOONG\Maps\L_Main.umap`
6. **엔진 5.7.4**로 프로젝트를 연다. 처음 열 때 **셰이더 컴파일이 오래 걸린다**(셰이더 캐시가 같이 오지 않기 때문, 정상).
7. 콘텐츠 브라우저에서 `YOONG/Maps/L_Main`을 연다. `Window > Levels`에 하위 레벨 4개가 보여야 한다. (이 파일들은 Git LFS 추적 대상으로 보관할 것을 권한다.)
8. ini는 이 묶음이 덮어쓰지 않는다. `CONFIG_NOTES.md`를 보고 이윤종 쪽에서 판단해 반영한다. 특히 Substrate·Lumen 설정이 다르면 같은 에셋이 다르게 보일 수 있다.

기존 프로젝트의 레벨 위에 붙일 때는 `Window > Levels > Add Existing`로 `L_Env_Sky`·`L_Arena_Art` 등을 붙이고 오프셋은 0,0,0 으로 둔다. 상위 레벨이 World Partition 이면 이 방법이 안 맞을 수 있으니 먼저 알려 달라.

## 3. 확인 요청 (5분)

1. `L_Main`을 열고 **스크린샷 1장**(기본 뷰포트, 노출은 건드리지 말 것)을 보내 달라.
2. **Output Log**(`Window > Developer Tools > Output Log`)에서 **빨간 에러(Error) 줄을 복사**해 보내 달라. 노란 경고는 개수만 적어도 된다.
3. 에러가 없으면 "에러 0"이라고만 알려 달라.
4. 로드 오류에 `Failed to load`, `Can't find file`, `missing`, `Shader compile` 같은 말이 보이면 해당 줄을 꼭 붙여 달라.

알려진 사항(이미 아는 것이라 놀라지 않아도 됨):

- 레벨 안에 `BO_TempLight` 같은 **임시 조명**이 남아 있을 수 있다(10/16 기록). 하늘·조명 소유는 `L_Env_Sky`다.
- `OPTIONAL_Epic_Mannequins`를 안 넣으면 임시 캐릭터 자리표시 2개에서 참조 오류가 난다.
- 마네킹 컨트롤 릭(`CR_Mannequin_Body`)이 Epic 개발자 폴더(`/Game/Developers/...`) 함수를 참조한다는 메시지는 Epic 템플릿 자체의 것이다.
- 일부 파일에 옛 경로 문자열(`/Game/Tutorial/...`, `/Game/ThirdPerson/Lvl_ThirdPerson` 등)이 남아 있으나 레벨 저장 이력 흔적이며 실제 참조가 아니다.

## 4. 연락

남융에게 직접 (팀 채팅 또는 전화). 문제 목록은 위 3항 그대로 붙여서 보내면 된다.
