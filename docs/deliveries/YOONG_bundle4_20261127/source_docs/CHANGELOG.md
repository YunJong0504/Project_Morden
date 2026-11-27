# CHANGELOG — 묶음 3 (11/19) 대비 (묶음 4, 11/27)

기준: 묶음 3 `YOONG_bundle3_20261119.zip`(1,273,544,621 B). 이번 묶음은 **증분**이다 — 파일 단위 최종 차이는 두 MANIFEST 의 경로 · SHA256 대조로 확정한다.

## ⚠ 이윤종 쪽 참조에 영향이 있는 것 (먼저 읽기)
| 에셋 | 변화 | 영향 |
|---|---|---|
| (기존 정식 이름 전부) | **바뀌지 않음.** 이번 묶음은 같은 경로 · 같은 이름의 에셋을 하나도 교체하지 않는다 | ABP · 몽타주 참조는 그대로 유지된다. 새 클립으로 옮길지는 이윤종 결정 |
| `Morden/Anims/A_Boss_Atk_Slam_v129` | **새 파일(새 판 이름)** — 묶음 3 `A_Boss_Atk_Slam`(v87)의 후속 | 길이 103 → 138키(1.700 → 약 2.28 s), 닿음 f44 → **f59**, **루트 모션 클립**(root f59 +34 cm · 끝 +68 cm). 판정 · 노티파이 프레임이 모두 밀린다 → `notify_table.md`. 시간표 질문 1건 → `질문_평타_시간표.md` |
| `Morden/Anims/A_Boss_Parried_v38` | **새 파일** — 묶음 3 `A_Boss_Parried`(v30)의 후속 | 시작 자세가 평타 v129 닿음(f59) 자세. root 0 에서 시작하므로 평타에서 루트 모션을 추출해 액터를 옮긴 뒤 전환 |
| `Park/Anims/A_P15_Parry_v40` | **새 파일** — 묶음 3 `A_P15_Parry`(v24)의 후속, **8.0 미달 임시판** | 짝 접촉 박성철 f10 = 보스 f59(옛 f44), 거리 260 cm. 길이 61키 · 60 Hz 1.000 s 로 같음 |
| `Park/Anims/A_P12_Attack1_60_v54t_cape` | **새 파일** — 묶음 3 `A_P12_Attack1`(v51)의 후속(망토판) | 접촉 f30 @60 유지(칼 원점 차 0.00 cm), 왼발 뜸 −1~−2 f. 같은 61키 · 60 Hz |
| `Park/Anims/A_P08_JumpStart_v19_cape_v01` · `A_P09_JumpAir_v18_cape_v01` · `A_P10_JumpLand_v19_cape_v01` | **새 파일** — 묶음 3 점프 `_Cape`(v17)의 후속 | 시작 18 → 16키, 공중 31키 같음, 착지 30 → 26키 |
| `Park/Anims/A_P02_Move38_v14as_cape_v01` · `A_P02_Move38_v14as` | **새 파일** — 묶음 3 `A_P02_Move38(_Cape)`(v10s)의 후속 | 같은 0.733 s 루프, 디딤 프레임 +1 키@30 (`notify_table.md`) |
| 모델 `Morden/SK_Boss_Morden_B` · `Park/v14b/SK_Park_v14b` | **새 파일(임시 메시)** — 묶음 3 은 옷 입힌 메시를 제외했었다 | 기준 몸(`SK_Morden_v05_wroot` · `SK_ParkSC_v04_ArmNull`)을 대체하는 것이 아니라 **나란히 추가**된다 |

## 새 파일 (묶음 3 에 없던 것)
| 경로 | 설명 |
|---|---|
| `/Game/YOONG/Characters/Morden/Anims/` `A_Boss_Atk_Slam_v129` · `A_Boss_Parried_v38` | 모르덴 평타 · 패링당함 새 판 |
| `/Game/YOONG/Characters/Park/Anims/` `A_P15_Parry_v40` · `A_P12_Attack1_60_v54t_cape` · `A_P08_JumpStart_v19_cape_v01` · `A_P09_JumpAir_v18_cape_v01` · `A_P10_JumpLand_v19_cape_v01` · `A_P02_Move38_v14as_cape_v01` · `A_P02_Move38_v14as` | 박성철 패링 · 평타 · 점프 3종 · 걷기(망토판 + 소켓 몸판) |
| `/Game/YOONG/Characters/Morden/SK_Boss_Morden_B` + 재질 12(`Materials/` · `Materials_B/`) · 텍스처 18(`Textures/` · `Textures_B/`) | 모르덴 게임 메시(임시) |
| `/Game/YOONG/Characters/Park/v14b/…` (메시 1 · 재질 10 · 텍스처 12) + `Park/_HairTest/v07/…`(10) + `Park/v09/T_Char_Park_Head_Albedo_v09` | 박성철 게임 메시(임시) — 머리 · 머리카락 재질이 `_HairTest/v07` · `Park/v09` 에 있어 같이 넣었다 |

## 교체 파일
없음(위 ⚠ 표 첫 줄). `SK_Morden_v05_wroot` · `SK_ParkSC_v04_ArmNull`(+`_Skeleton`)은 의존으로 같이 들어 있으나 묶음 3 과 같은 파일이다.

## 소켓 · 스켈레톤 · 재질 · 참조
| 항목 | 묶음 3 | 이번 | 비고 |
|---|---|---|---|
| 왕의 검 · 박성철 소켓 | — | 변경 없음(이번 묶음에 검 없음) | 묶음 3 `sockets_table.md` |
| 스켈레톤 | 박성철 89 · 모르덴 `weapon_root` 포함 | 변경 없음 | 새 클립 모두 같은 스켈레톤 |
| 재질 · 레벨 · 맵 | — | 변경 없음 | 맵 · 검은 이번에 안 보냄 |

## 삭제 · 보내지 않는 것
- 이윤종 쪽이 지울 파일 없음(교체 · 삭제 · 이름 변경 0).
- 보내지 않는 것은 `README.md` 6절.
