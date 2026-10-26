# 묶음 1 — 검(박성철 v0.6 · 왕의 검 v0.7) · 소켓표 · 이동 곡선 · 튜토리얼 수정본 · 아레나(보스 맵) 현재 판

> 상태: **전달용 (2026-10-26).** 만든 때 · 기준 커밋 · 엔진 빌드 · 왕의 검 소켓 값은 빌더(`tools/build_handoff_bundle.py`)가 빌드 시점에 자동으로 채운다. 남은 빈 칸은 PIE/MapCheck 결과 등 사람이 확인해 적는 칸이다. **왕의 검 v0.7 과 모르덴 소켓이 확정되기 전에는 빌더가 멈춘다.**
> 받는 쪽 형식: 이윤종 회신 8절 (`README` · `MANIFEST.json` · `CONFIG_NOTES` · 변경 목록 · 애니 표 · 노티파이 표 · 무기/리그 · 라이선스).

## 1. 버전 · 상태

| 항목 | 값 |
|---|---|
| 묶음 이름 | `bundle1_20261026` |
| 만든 때 | 2026-10-26 17:08 (빌더 자동) |
| 기준 커밋 | YOONG 프로젝트 `478ffb4cea91` / 작업 저장소 `fcf3b385499e (dirty)` (빌더 자동, `MANIFEST.json` `base_commits` 와 같음). 묶음에 들어간 파일 중 커밋 안 된 것이 있으면 빌더가 중단하므로(`uncommitted_in_bundle` 비어 있음) 작업 저장소의 dirty 표시는 다른 작업 때문일 수 있다 |
| 엔진 | UE 5.7.4 (빌드 `5.7.4-51494982`) — 동일해야 열림 |
| 형식 | `/Game/YOONG/` 폴더 구조 유지 zip, 풀면 `Content/YOONG/...` |
| 검 상태 | 박성철 대검 **v0.6** (손잡이 단면 0.7배, 1.300 m) / 모르덴 왕의 검 **v0.7** (박성철 대검 v0.6 의 정확한 x1.5, 1.950 m). **소켓 확정 (10/26): 박성철 `Grip_R` -0.0578 / `Grip_L` -0.1909 m, 왕의 검 `Grip_R` -0.0852 / `Grip_L` -0.28627 m** (가드 중심 기준, 검 로컬) |
| 동작(클립) | **이번 묶음에는 없음** (`anim_table.md`). 다만 10/26 에 사양이 정해진 것은 표에 적어 둠: 패링 `A_P15_Parry` 30f(판정 [0,6) · 회복 [6,30) @30), 이동 `Move38`(3.8 m/s) 하나, **느린 걷기 없음** |
| 아레나 | **이번 묶음부터 아레나가 들어간다 (융님 10/26 결정).** `L_Main`(시작 맵) · `L_Arena_Art` · `L_Arena_Blockout` · `L_Tutorial_Blockout` · `L_Env_Sky` 5개 레벨과 이들이 쓰는 아레나 메시 · 석재 재질 · 텍스처 · 하늘. **아레나 바닥 = 10/26 오후 판: 바닥 메시 `SM_Arena_Floor_Irregular_v03ib3` + 재질 `M_Arena_Floor_v3f` / `MI_Arena_Floor_v3f`(정점색 R 비트 디코드), `L_Arena_Art` 에서 옛 `ArtFloor_v3d` 는 숨기고 `ArtFloor_v03ib3` 를 배치, TEMP 원판 2개 윗면 -3.5 cm, `Moss_Base` 0.71. 정면 보조광 `ARENA_FacadeFill_Rect`(85 cd · 7300 K, 조명 채널 1 — 영묘 정면과 석상 13개만 받음)가 켜져 있다. 바닥 전용 보조광 `ARENA_FloorFill_Cool_Rect`(채널 2)는 만들어 두었지만 **꺼진 상태**다(컷씬 검 킥커 조명과 채널이 겹치는지 확인 중).** 근거 `reports/floor_arena_v3f_20261026.md`(바닥) · `reports/floor_fill_ab_20261026.md`(보조광). 영묘(`SM_Arena_Mausoleum_*`) 일부도 작업 중이라 다음 묶음에서 바뀔 수 있다 |
| 합격 상태 | 검: 뜬 파츠 0 · 매니폴드 · 길이 1.300 m / 1.950 m 통과. 소켓: UE 소켓 프로브 두 검 모두 이름 5개 · 위치 ±0.05 cm · 회전 0 · 배율 1 **OK** (UE 5.7.4 프로브, 10/26 11:16 왕의 검 / 11:25 박성철 대검 재반입 직후; 박성철 grip_R -5.78 · grip_L -19.09 cm, 왕 grip_R -8.52 · grip_L -28.627 cm). 튜토리얼: PIE 통과 — 점프 0.50 m 장애물은 점프로 통과(걸어서는 막힘), 앉기 1.50 m 통로는 앉아서 통과(서면 막힘) (10/26 11:16~11:22). 아레나: `L_Main` 로드 시 자동 Map Check 오류 0 · 경고 0 (수동 Map Check 는 돌리지 않음), 아레나 시작점 걷기 OK, 시작점이 2개인 점은 4절 |

## 2. 들어 있는 것

| 구분 | 내용 | 비고 |
|---|---|---|
| 검 | `SM_PlayerGreatsword` (v0.6), `SM_KingSword` (v0.7) (+ 재질 인스턴스 `MI_PlayerSword_Blade` `MI_Sword_Blade` `MI_Sword_Bronze` `MI_Sword_Leather`, 부모 `M_Sword_V02`, 마스크 `T_KingSword_EngraveMask_v02`, 재질 매개변수 컬렉션 `MPC_Ending` 1개) | UE 반입 FBX 단위 cm, 소켓 상대 배율 1. `MPC_Ending` 은 `M_Sword_V02` 가 참조해 빠지면 재질 컴파일이 실패해서 `Cinematics/` 제외 규칙의 유일한 예외로 넣음 (애니매틱 시퀀스는 안 보냄) |
| 레벨 | `L_Main`(시작 맵, 빈 persistent) · `L_Tutorial_Blockout`(수정본) · `L_Arena_Art`(최종 아트 아레나) · `L_Arena_Blockout`(블록아웃, 콜리전 · 경계) · `L_Env_Sky`(하늘 · 원경) | 튜토리얼: 점프 장애물 0.50 m · 앉기 통로 맑은 높이 1.50 m. 아레나: 현재 판. **보내지 않는 레벨:** `L_Lookdev_Floor` · `L_MaterialBoard`(룩데브 확인용) |
| 아레나 에셋 | 영묘(`Arena/Mausoleum` 26) · 회랑 칸(`Arena/Arcade` 16) · 바닥(`Arena/Floor` 7) · 애도 석상(`Arena/Statues` 12) · 거치대 · 사슬(`Arena/SwordStand` 2) · 석관(`Arena/Tomb` 2) + 석재 재질 인스턴스 · 마스터(`Kit/Materials` 27) · 텍스처(`Kit/Textures` 26) + 하늘(`Env/Sky` 5) | 총 약 689 MB(패키지 137개)의 대부분이 텍스처 · 석상 스캔 · 하늘이다(`Kit/Textures` 390 MB · `Arena/Statues` 122 MB · `Arena/Arcade` 90 MB · `Arena/Mausoleum` 61 MB · `Env/Sky` 36 MB). `/Game/YOONG/` 밖 참조 0 · `_Test` · `_Debug` · `_AnimProxy` · `Characters/Eval` 참조 0 (`MANIFEST.json` `external_game_refs` 비어 있음 · `excluded_by_rule` 비어 있음) |
| 문서 | README · CONFIG_NOTES · CHANGELOG · sockets_table · anim_table · notify_table · weapon_rig · licenses · `root_motion_curves_v01.md` | `docs/` 폴더 |
| MANIFEST | 모든 파일의 경로 · 크기 · SHA256 · 기준 커밋 · 엔진 빌드 · 필요 플러그인 | 루트 `MANIFEST.json` |

받은 뒤 순서(회신 8절): 작업 저장·커밋 -> 시험 복사본 검수 -> 본 프로젝트 갱신 -> 복제본 확인. 원본 에셋은 직접 고치지 않는다.

## 3. 시작 맵 · 확인 방법

- 시작 맵: `/Game/YOONG/Maps/L_Main` (빈 persistent). **하위 레벨 4개를 항상 로드**한다: `L_Tutorial_Blockout` · `L_Arena_Blockout` · `L_Arena_Art` · `L_Env_Sky`, 모두 오프셋 0 (두 맵이 같은 월드 좌표). 스트리밍을 넝쿨 베기 시점 로드로 바꾸는 일은 이윤종 합의 항목(`CONFIG_NOTES.md` 4절). 10/20 시험 묶음과 같은 구조다. `L_Main` 은 10/20 시험 묶음 이후 한 번 바뀌었다(10/21 14:12, 시험 캐릭터 4개를 `_Test` 레벨로 옮김). 하위 레벨 4개는 10/26 로드에서 모두 올라왔다. 하위 레벨 오프셋 값 자체는 이번에 따로 재지 않았다.
- 확인 순서
  1. zip 풀기 후 `MANIFEST.json`의 SHA256과 대조 (`Get-FileHash`).
  2. 엔진 5.7.4 에서 `L_Main` 열기 -> Levels 창에 하위 레벨 4개가 모두 로드됨 · Output Log 에 누락 참조 0 · MapCheck 오류 0. 10/26 UE 확인: 의존 탐색 128개 패키지에서 누락 참조 0 · `/Game/YOONG` 밖 참조 0, 로드 시 자동 Map Check 오류 0 · 경고 0, 옛 경로 경고 0.
  3. 검 두 개: 메시 열기 -> 소켓 5개 이름(`Grip_R` `Grip_L` `guard` `tip` `pommel`) · 위치가 `sockets_table.md` 와 일치 · 소켓 상대 배율 1.
  4. 튜토리얼: PIE 로 점프 0.50 m 장애물(점프로 통과, 걸어서는 불가), 앉기 통로 1.50 m(앉아서만 통과, 앉은 높이 1.2 m) 확인.
  5. 아레나: PIE 로 `L_Main` 시작 -> 아레나 `PlayerStart_Arena`(UE 좌표 (750, 0, 100)) 또는 걸어서 안개문 -> 영묘 · 회랑 · 바닥 · 하늘이 보이고, 전투 바닥에서 막히는 것 없이 걸어 다닐 수 있음, 경계 6 m 투명 블로킹에서 멈춤. 스폰이 튜토리얼 / 아레나 중 어느 쪽이 될지는 PlayerStart 2개라 보장되지 않는다 (`reports/streaming_v01_report.md` 3절). 10/26 확인: PIE 자동 스폰은 `PlayerStart_Tutorial`(-10150, -6104, 1301)이 선택됐고, `PlayerStart_Arena`(750, 0)로 옮기면 바닥 위(z 92.2)에서 걷기 OK. 영묘 · 하늘 육안 확인과 6 m 경계 정지는 이 기록에 없다(받는 쪽 확인).
- 처음 열 때 셰이더 컴파일 대기(석재 마스터 · 텍스처 약 390 MB 포함)는 정상이고 오래 걸릴 수 있다.

## 4. 알려진 문제

- 검 FBX 게이트에서 v0.4 부터 이어진 미해결 항목: D3 · E1 · E3, 왕의 검 F2 · G1 (v0.6 기준 기록, `reports/sword_v06_grip_20261023.md`). 왕의 검 v0.7 게이트 결과는 `reports/king_sword_v07b_20261026.md` (v0.7b, asset-qa 통과).
- 박성철 깃(collar)이 가는 손잡이 위에서 약간 더 두드러져 보임 (조정 제안은 10/26 이후).
- 이동 곡선 표는 **추천안 적용 상태** — 이윤종 PIE 시험값으로 바뀌면 다시 뽑는다.
- 전투 코드 · 입력 · 게임 모드 · 시작 맵은 건드리지 않았다.
- 검 재질 `M_Sword_V02` 가 `/Game/YOONG/Cinematics/Animatic/MPC_Ending` 을 참조하므로 그 한 개만 묶음에 넣었다 (10/26 결정). 나머지 `Cinematics/` 는 보내지 않는다.
- **검 uasset 은 UE 재반입 뒤에 갱신해야 한다** (UE 쪽 uasset 날짜가 10/20 이고 소켓 값은 uasset 안에 있다). 빌더는 uasset 이 FBX 보다 오래되면 멈춘다 — 보내는 uasset 이 박성철 v0.6 / 왕 v0.7 반입본이 맞는지 `MANIFEST.json` 의 파일 크기 · SHA256 과 소켓 프로브로 받는 쪽에서도 확인.
- **아레나 바닥 = 10/26 오후 판: 바닥 메시 `SM_Arena_Floor_Irregular_v03ib3` + 재질 `M_Arena_Floor_v3f` / `MI_Arena_Floor_v3f`(정점색 R 비트 디코드), `L_Arena_Art` 에서 옛 `ArtFloor_v3d` 는 숨기고 `ArtFloor_v03ib3` 를 배치, TEMP 원판 2개 윗면 -3.5 cm, `Moss_Base` 0.71. 정면 보조광 `ARENA_FacadeFill_Rect`(85 cd · 7300 K, 조명 채널 1 — 영묘 정면과 석상 13개만 받음)가 켜져 있다. 바닥 전용 보조광 `ARENA_FloorFill_Cool_Rect`(채널 2)는 만들어 두었지만 **꺼진 상태**다(컷씬 검 킥커 조명과 채널이 겹치는지 확인 중).** 옛 바닥 `SM_Arena_FloorSlab_*` 4조각 · 묘석판 `SM_Arena_GraveSlab_*` 3종과 `MI_Kit_StoneC_Floor` 는 에셋으로는 남아 있으나 현재 레벨에서는 쓰지 않는다(숨김). 바닥 재질은 Nanite 변위를 쓰지 않는다(변위 켜기는 바닥 승인 조건에서 분리됨). 바닥 전용 보조광을 켜려면 `ARENA_FloorFill_Cool_Rect` 의 가시성을 켜고(저장값 270 cd) 채널 2 를 받는 액터(`ArtFloor_v03ib3` · TEMP 2개)를 확인한다 — 단 검 킥커와 채널 겹침 확인이 끝나기 전에는 켜지 말 것.
- 영묘 일부(`Chamber_Back` · `Facade` · `Portal` · `RoofCollapsed` · `Spire`)는 10/26 에 UE 에서 정식 반입 작업 중이었고, 이 묶음은 **빌드한 시점의 디스크 판**이다. 같은 날 더 바뀌면 다음 묶음에 반영.
- 아레나 레벨 크기가 크다(약 689 MB). 첫 열기 · 셰이더 컴파일 · 디스크 · 전송 시간 부담이 있다.
- `L_Main` 에 `PlayerStart` 가 2개(튜토리얼 · 아레나)다. PIE 자동 스폰은 튜토리얼 쪽이다. 아레나에서 시작하려면 `PlayerStart_Arena` 로 옮기거나 하나를 지워야 하는지 이윤종이 정한다.
