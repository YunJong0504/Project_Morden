# CHANGELOG — 10/20 시험 묶음 대비 (10/26)

기준: `YOONG_map_test_20261020.zip` (YOONG 924480bd, 파일 185개, `Content/YOONG` 155 패키지). 아래는 **다른 점만**. 새 파일 · 교체 · 삭제를 구분한다. 10/26 에 `MANIFEST.json` 과 대조해 확정한다.

## 이번 묶음의 큰 변화 (10/20 대비)
- **검:** 박성철 대검 **v0.6** — 손잡이 단면 **0.7배**(실제 롱소드 굵기), 가드는 `FLAT_GUARD`(v0.5 가드 유지). 모르덴 왕의 검 **v0.7** — 박성철 대검 v0.6 의 정확한 x1.5 (깃 · 가드 약 0.7배로 줄이고 가죽 손잡이를 폼멜 쪽으로 늘림, 전체 1.950 m 유지). 길이 · 폼멜 불변. 10/20 묶음의 검은 이전 판이었다(YOONG 924480bd 에는 검 uasset 이 있으나 내용이 다름 — 10/20 zip 실제 내용 확인 필요). (`reports/sword_v06_grip_20261023.md`)
- **튜토리얼 v0.2b:** 점프 장애물 0.70 -> 0.50 m, 앉기 통로 맑은 높이 1.30 -> 1.50 m, 블록아웃 351개 재생성, PIE 통과. (`reports/tutorial_blockout_v02b_20261024.md`)
- **소켓:** 박성철 `Grip_R` -0.0578 / `Grip_L` -0.1909 m 확정 (10/26 승인). 왕의 검 `Grip_R` -0.0852 / `Grip_L` -0.28627 m 확정 (v0.7 위 모르덴 손 재맞춤, `sockets_table.md`).
- **클립 사양(이번 묶음에는 클립 없음, `anim_table.md`):** 패링 `A_P15_Parry` 30f (판정 [0,6) · 실패 회복 [6,30) @30, 이윤종 회신 2.5절 · 커밋 5866f590 / ae512c3a), 이동은 `Move38` 하나(3.8 m/s)와 앉아 걷기 1.5 m/s, **느린 걷기(`A_P03_Walk14`)와 걷기↔달리기 전환 클립은 없음**.
- **아레나 포함 (10/26 융님 결정):** `L_Main` · `L_Arena_Art` · `L_Arena_Blockout` 을 함께 보낸다 (+ 튜토리얼 · `L_Env_Sky`). 10/20 시험 묶음 대비 달라진 아레나 에셋은 아래 "교체 파일" 표. 영묘 · 재질은 **빌드 시점 디스크 판**. 아레나 바닥 = 10/26 오후 판: 바닥 메시 `SM_Arena_Floor_Irregular_v03ib3` + 재질 `M_Arena_Floor_v3f` / `MI_Arena_Floor_v3f`(정점색 R 비트 디코드), `L_Arena_Art` 에서 옛 `ArtFloor_v3d` 는 숨기고 `ArtFloor_v03ib3` 를 배치, TEMP 원판 2개 윗면 -3.5 cm, `Moss_Base` 0.71. 정면 보조광 `ARENA_FacadeFill_Rect`(85 cd · 7300 K, 조명 채널 1 — 영묘 정면과 석상 13개만 받음)가 켜져 있다. 바닥 전용 보조광 `ARENA_FloorFill_Cool_Rect`(채널 2)는 만들어 두었지만 **꺼진 상태**다(컷씬 검 킥커 조명과 채널이 겹치는지 확인 중).
- 블렌더 5.2.3 LTS 로 작업 도구가 바뀌었으나 FBX 는 5.1 과 노드 · 정점 · 바운드 · 소켓이 동일 (이윤종 영향 없음).

## 새 파일
| 경로 | 설명 |
|---|---|
| `/Game/YOONG/Props/Swords/SM_PlayerGreatsword` | 박성철 대검 v0.6 (10/20 묶음에는 검 없음 — 레벨이 참조하던 임시 검 `SM_Sword_Temp_Player` 뿐) |
| `/Game/YOONG/Props/Swords/SM_KingSword` | 왕의 검 v0.7 |
| `/Game/YOONG/Props/Swords/MI_PlayerSword_Blade`, `MI_Sword_Blade`, `MI_Sword_Bronze`, `MI_Sword_Leather`, `M_Sword_V02`, `T_KingSword_EngraveMask_v02` | 검 재질 인스턴스 · 부모 재질 · 각인 마스크 (검 메시가 참조). 10/20 묶음에는 검이 없어 새 파일 |
| `/Game/YOONG/Env/Sky/v3/T_Env_Sky_kloppenheim_01_v3B_sky_zen05`, `..._v3K3_sphere` | 하늘 v3 텍스처 2개 (`L_Env_Sky` 가 참조) |
| `/Game/YOONG/Cinematics/Animatic/MPC_Ending` | 재질 매개변수 컬렉션 1개 (`M_Sword_V02` 가 참조해서 `Cinematics/` 제외의 예외로 포함) |
| `docs/root_motion_curves_v01.md` | 이동 곡선 표 (구르기 2.0/2.25/2.5 m · 강화 찌르기 70 cm · 피격 후퇴 70 cm · 이동 3.8 m/s · 앉아 걷기 1.5 m/s) |

## 교체 파일
| 경로 | 이전 판과 달라진 점 |
|---|---|
| `/Game/YOONG/Maps/L_Tutorial_Blockout` | 점프 장애물 0.70 -> 0.50 m, 앉기 통로 맑은 높이 1.30 -> 1.50 m, 걷기 속도 기준 4.5 -> 3.8 m/s. 연석 0.5 m 는 6 m 블로킹 규칙 그대로 (`docs/design/tutorial_obstacle_heights_20261024.md`) |
| `/Game/YOONG/Maps/L_Main`, `L_Arena_Art`, `L_Env_Sky` | `L_Main` 은 하위 레벨 4개 소프트 참조 구조 그대로(파일 내용은 10/20 판과 다름), `L_Arena_Art` 는 영묘 · 정면 · 포털 · 첨탑 교체 반영 배치, `L_Env_Sky` 는 하늘 v3 텍스처 참조 (`L_Arena_Blockout` 은 10/20 판과 같음) |
| 바닥 `Arena/Floor/SM_Arena_Floor_Irregular_v03ib3` (새) + `M_Arena_Floor_v3f` · `MI_Arena_Floor_v3f` (새), `L_Arena_Art` 의 `ArtFloor_v3d` 숨김 · `ArtFloor_v03ib3` 배치 · TEMP 원판 -3.5 cm · 정면 보조광 `ARENA_FacadeFill_Rect` 85 cd 7300 K(채널 1) · 바닥 전용 보조광 `ARENA_FloorFill_Cool_Rect`(꺼짐, 채널 2) | 10/26 오후 변경. 근거 `reports/floor_arena_v3f_20261026.md` · `reports/floor_fill_ab_20261026.md` |
| 영묘 메시 `Arena/Mausoleum/` `SM_Arena_Mausoleum_Facade` · `_Portal` · `_Chamber_Back` · `_RoofCollapsed` · `_Spire` · `_Buttress` · `_Chamber_Side_W` · `_DoorLeaf` · `_DoorLeaf_W` · `SM_Arena_MausoleumStairs` | 10/20 판과 내용이 다름 (영묘 v0.5 정식 반입 · 첨탑 · 포털 · 뒤 묘실, 10/26 UE 작업 중 — 빌드 시점 판) |
| 재질 `M_Kit_Stone` · `MI_Kit_StoneA_Stairs` · `MI_Kit_StoneB_Purbeck` · `MI_Kit_StoneC_Floor` · `MI_Env_SkySphere` | 10/20 판과 내용이 다름 (`MI_Kit_StoneC_Floor` 는 옛 바닥 재질로 현재 레벨에서는 쓰지 않음 — 현재 바닥은 `MI_Arena_Floor_v3f`) |
| 그 밖의 아레나 에셋 | 10/20 판과 **같음** (파일 해시 기준 109개 · 637 MB 동일: 회랑 칸 · 바닥 메시 · 석상 · 거치대 · 석관 · 대부분의 텍스처). 최종 목록은 `MANIFEST.json` 대조로 확정 |

## 달라진 소켓 · 스켈레톤 · 재질 · 참조
| 항목 | 10/20 | 이번 | 비고 |
|---|---|---|---|
| 검 손잡이 단면 | (검 없음) | 박성철 0.7배(타원 34.6 x 28.2 mm) / 왕 x1.5(52.0 x 42.3 mm) | 길이 1.300 m / 1.950 m · 가드 · 폼멜 불변 |
| 소켓 | (검 없음) | `Grip_R` `Grip_L` `guard` `tip` `pommel` 5개 (박성철 -0.0578 / -0.1909, 왕 -0.0852 / -0.28627) | `sockets_table.md` |
| 칼 부착 기준 | `hand_r` 임시 부착 (이윤종 쪽 현재) | `weapon_root` 본 권장 + `weapon_r` 함께 | `weapon_rig.md` — 이윤종 ABP 확인 필요 |
| 스켈레톤 | 템플릿 마네킹 | 변경 없음 (이번 묶음에 스켈레톤 · 클립 없음) | |
| 재질 | (검 없음) | 검 재질 `M_Sword_V02` 계열 인스턴스 4개 + 각인 마스크 v02 (자체 제작) | 위 새 파일 표 |
| 참조 | 하위 레벨 4개 | 변경 없음 (`L_Main` 하위 레벨 4개 소프트 참조 그대로 — 시작 맵 `L_Main`) | 검 재질 `M_Sword_V02` 가 `/Game/YOONG/Cinematics/Animatic/MPC_Ending` 을 참조 -> 그 한 개만 포함 |

## 삭제
- 이번 묶음에서 이윤종 쪽이 지워야 할 파일: 없음 (임시 검 `SM_Sword_Temp_Player` 는 검 교체 후 참조 정리는 이윤종 판단)
- 이 묶음의 레벨에서 더는 참조되지 않아 **빠진** 10/20 판 파일(YOONG 924480bd 기준): 석상 텍스처 · 메시 6개, 키트 재질 · 텍스처 일부(이전 판석 · 구판 재질 등). 받는 쪽에 남아 있어도 해가 없고(참조 0), 지워도 되는지는 이윤종 판단 — 지우는 것을 요구하지 않는다.
- 보내지 않는 것: 평가 합격 전 캐릭터 · 동작, 애니매틱 시퀀스(`MPC_Ending` 1개만 예외), `_Test` · `_Debug` · `_AnimProxy` · `Characters/Eval`, 룩데브 레벨 `L_Lookdev_Floor` · `L_MaterialBoard`, 미참조 옛 텍스처 (`MANIFEST.json` `excluded_by_rule`).
