# CHANGELOG — 묶음 2 (10/29) · 묶음 2a-1 (10/29) 대비 (묶음 3, 11/19)

기준: 묶음 2 `YOONG_bundle2_20261029.zip`(898,512,945 B, 187 파일) + 묶음 2a-1 `YOONG_bundle2a1_20261029.zip`(389,565 B, 10 파일). 이번 묶음은 **전체 재포장**이다. 파일 단위 최종 차이는 두 MANIFEST 의 경로 · SHA256 대조로 확정한다(`CODEX_적용_안내.md` 4단계). 아래 숫자 가운데 "11/19 14시 조사"는 맵 6개만 지정한 드라이런 비교라 최종 값과 다를 수 있다.

## ⚠ 이윤종 쪽 참조에 영향이 있는 것 (먼저 읽기)
| 에셋 | 변화 | 영향 |
|---|---|---|
| `/Game/YOONG/Characters/Park/Anims/A_P01_Idle` | **같은 경로 · 같은 이름, 내용 교체** — 묶음 2 의 v03b → v07 (둘 다 91키 · 30 Hz · 3.000 s · 루프) | 길이 · fps 는 같고 자세가 바뀌었다. ABP 참조는 유지된다. 재판독 8.00(경계) |
| `/Game/YOONG/Characters/Park/Anims/A_P15_Parry` | **같은 경로 · 같은 이름, 내용 교체** — 묶음 2a-1 의 v04A → v24 (둘 다 61키 · 60 Hz · 1.000 s) | 길이는 같고 동작이 바뀌었다(접촉 자세가 보스 평타와 짝을 맞춤). 패링 창 타이밍은 이윤종 결정이라 영향 없음 |
| `/Game/YOONG/Characters/Park/Anims/A_P12_Attack1` | **같은 경로 · 같은 이름, 내용 교체** — 지난 묶음의 옛 v06 → v51 (둘 다 61키 · 60 Hz · 1.000 s) | 길이는 같고 동작이 바뀌었다(칼–몸 겹침 해소, 접촉 f44 까지는 이전과 같고 f45 이후 회수 동작이 새로움). 판독 8.8 |
| `/Game/YOONG/Characters/Park/Anims/A_P19_HitFront` | **바뀌지 않음** — 묶음 2a-1 의 v04b(17키 · 30 Hz · 0.533 s) 그대로. **미확정 · 교체 예정** | 최신 판 v11(41키 · 60 Hz · 0.667 s)은 7.83 으로 8.0 미달이라 이번에도 안 넣었다. 나중에 교체되면 같은 경로 · 같은 이름이고 길이가 0.533 → 0.667 s 로 바뀐다 |
| 맵 `L_Main` | 하위 레벨 **4 → 5개**(`L_Arena_HfProps_20261117` 추가) | 이윤종 상위 레벨에 `L_Main` 을 `Add Existing` 으로 붙였다면 로드되는 레벨이 늘어난다 |
| 맵 `L_Env_Sky` (확인됨) · 그 밖에 레벨 파일 2개 | 묶음 2 와 파일 크기가 다르다(조사에서 레벨 3개가 크기 변경으로 잡혔고 `L_Env_Sky` 만 이름이 확인됨. `L_Arena_Art` 마지막 수정은 11/06) | 묶음 2 의 같은 이름 레벨을 이 판으로 교체 |
| 이름 변경 · 삭제 | **이름을 바꾼 에셋 없음.** 정식 이름 에셋은 모두 새로 생성했다(리다이렉터 없음) | 이윤종 쪽에서 지울 파일: 이윤종 확인 필요: 묶음 2 MANIFEST 대비 이 묶음에 없는 파일 목록은 `CODEX_적용_안내.md` 6번 스크립트가 이윤종 쪽 `Content\YOONG` 와 새 MANIFEST 를 대조해 뽑는다(이 묶음 쪽에서는 이름을 바꾼 에셋이 없다) |

## 이번 묶음의 큰 변화
- **애니 정식 이름 에셋 31개** (박성철 14 · 모르덴 17): 판 번호 없는 이름(`A_<클립>`)으로 UE 에 만들었다(27개 신규 + 3개 재반입(`A_P01_Idle` · `A_P15_Parry` · `A_P12_Attack1`) + HitFront 유지). FBX 와 키 수 · fps · 길이 · 스켈레톤 · 루트 끝이 모두 일치함을 확인했다(`anim_table.md`). 겹침 해소판(한손 평타 · 패링당함 · 돌진 3부작 · 박성철 평타 · 사망 · 모르덴 사망)은 채택본보다 점수가 0.1~0.7 낮다. 한손 평타는 f45 이후 동작을 새로 지었다(접촉 f44 까지 이전과 같음). 패링당함 f0 의 왼팔은 한손 평타 f44 의 왼팔과 다르다(블렌드로 이어짐).
- **맵 추가:** `L_Arena_HfProps_20261117`(AI 3D 소품 36 액터, 11/17 — 약관 미확인), `L_Tutorial_Assembly_20261105`(튜토리얼 미술 조립판, 11/05 — `L_Main` 에 연결 안 됨). 튜토리얼은 블록아웃 `L_Tutorial_Blockout`(10/24)과 함께 둘 다 들어 있다.
- **아레나 에셋 변경 · 추가 (11/19 14시 조사):** 묶음 2 대비 추가 134 파일(313.8 MB) — `Arena/Arcade` 14 · `Arena/Backdrop` 16 · `Arena/Curb` 2 · `Arena/Floor` 3 · `Arena/Materials` 19 · `Kit/HfProps_20261117` 78 · 레벨 1 등. 크기가 달라진 것 8 — `ArcadeBay_NicheW` · `ArcadeBay_TallW` · `Mausoleum_Chamber_Back` · `Mausoleum_Portal` · `Mausoleum_Spire` · 레벨 3개.
- **캐릭터 기준 메시 · 스켈레톤 추가:** `SK_BaseMesh_Park_v2_r3c_wroot_20261029`, 모르덴 `SK_Morden_v05_wroot` + `_Skeleton`(`weapon_root` 본 있음). 묶음 2 시점의 모르덴 스켈레톤에는 `weapon_root` 가 없었다 → 이제 있다.
- 전체 규모: 묶음 2 187 파일 · 918 MB → 이 묶음은 `MANIFEST.json` `totals` 참조(11/19 14시 조사 기준 맵 클로저만 291 파일 · 1,169 MB).

## 새 파일 (묶음 2 · 2a-1 에 없던 것, 대표)
| 경로 | 설명 |
|---|---|
| `/Game/YOONG/Characters/Park/Anims/` `A_P02_Move38` · `A_P08_JumpStart` · `A_P09_JumpAir` · `A_P10_JumpLand` · 각 `_Cape` 4개 | 박성철 기본 이동 · 점프 3종 + 망토판 |
| `/Game/YOONG/Characters/Morden/Anims/` `A_Boss_Death` · `Walk_Fwd` · `Walk_Back` · `Walk_Start` · `Walk_Stop` · `Step_L` · `Step_R` · `Turn_90_L` · `Turn_90_R` · `Turn_180` | 모르덴 확정 클립 10 |
| `/Game/YOONG/Characters/Morden/SK_Morden_v05_wroot` (+`_Skeleton`) | 모르덴 기준 메시 · 스켈레톤 |
| `/Game/YOONG/Characters/Park/BaseMesh_r3c/SK_BaseMesh_Park_v2_r3c_wroot_20261029` | 박성철 기준 메시(옷 없음) |
| `/Game/YOONG/Maps/L_Arena_HfProps_20261117` · `L_Tutorial_Assembly_20261105` | 새 레벨 |
| `/Game/YOONG/Kit/HfProps_20261117/…` · `/Game/YOONG/Tutorial/Meshes/…` | AI 3D 소품 · 튜토리얼 미술 메시 (맵 닫힘으로 자동 포함) |
| `docs/root_plan_start_v19.json` · `docs/root_plan_stop_v22.json` | 모르덴 걷기 시작 · 멈춤 루트 계획 |

## 교체 파일
| 경로 | 달라진 점 |
|---|---|
| `Characters/Park/Anims/A_P01_Idle` · `A_P15_Parry` · `A_P12_Attack1` | 위 ⚠ 표 |
| `Maps/L_Main` | 하위 레벨 5개 |
| `Maps/L_Env_Sky` 외 레벨 2개 · `Arena/Mausoleum/…Chamber_Back` · `…Portal` · `…Spire` · `Arena/Arcade/…NicheW·TallW` | 크기 변경 — 내용은 MANIFEST SHA256 대조로 확인 |

## 소켓 · 스켈레톤 · 재질 · 참조
| 항목 | 묶음 2 | 이번 | 비고 |
|---|---|---|---|
| 왕의 검 소켓 | `Grip_R` -0.1084 / `Grip_L` -0.28627 | 변경 없음 | `sockets_table.md` |
| 박성철 소켓 | -0.0578 / -0.1909 | 변경 없음 | |
| 박성철 스켈레톤 | `weapon_root` 추가(71본) | 변경 없음 | 모든 박성철 클립이 이 스켈레톤 |
| 모르덴 스켈레톤 | 없음 | `SK_Morden_v05_wroot_Skeleton`(클립 트랙 71본, `weapon_root` 포함. UE 메시는 119본) | 모르덴 모든 클립이 이 스켈레톤 |
| 하위 레벨 | 4개 | 5개 | 위 ⚠ 표 |

## 삭제 · 보내지 않는 것
- 이윤종 쪽이 지워야 할 파일: 위 ⚠ 표의 '이윤종 확인 필요' 참조.
- 보내지 않는 것은 `README.md` 5절. 특히 8.0 미만 · 점수 없음 · 미제작 애니, 옷 입힌 캐릭터 후보 메시, 시험 레벨, VFX · 음향 · UI.
