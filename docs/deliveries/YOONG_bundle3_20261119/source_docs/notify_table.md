# 노티파이 / 이벤트 표 — 제안값 (묶음 3, 11/19)

**이 표의 모든 값은 제안이다. 노티파이는 UE 에셋에 넣지 않았다.** 게임플레이 타이밍(무적 · 패링 창 · 보스 프레임 · 타격 창 · 입력 버퍼)은 이윤종이 정한다 — 이 표 값으로 확정하지 않는다.
가정: 아래 이름은 이윤종 C++ 에 없다. 이윤종 쪽 기존 클래스 · 이벤트와 겹치면 이윤종 이름을 따른다. 프레임 단위는 칸마다 적는다(@30 = 30 Hz 격자, @60 = 60 Hz 프레임). 값이 문서에 없으면 "없음 — 이윤종 결정"이라고 적었다.

## 1. 채택본 기준으로 문서에 값이 있는 것 (근거 있음)
| 클립 | 이름 (제안) | 시각 | 의미 | 근거 |
|---|---|---|---|---|
| `A_Boss_Walk_Start` (v19, 60 Hz 63키) | `AN_Boss_Step_R` | **f40** @60 (참고: 오른발 이륙 f10 · 왼발 이륙 f46) | 걸음 접지 이벤트 | 현황판 11/18 걷기 시작 행(v18 기준 기록 — v19 가 같다는 문서는 없음. 단위는 60 Hz 클립 프레임으로 읽었으나 문서에 단위 명시 없음) |
| `A_Boss_Walk_Stop` (v22, 60 Hz 59키) | `AN_Boss_Step_L` / `AN_Boss_Step_R` | **f20 / f43** @60 | 걸음 접지 이벤트 | 11/18 결정 대기 문서의 이윤종 메모 · 현황판 |
| `A_Boss_Walk_Back` (v12, 30 Hz 41키) | `AN_Boss_Step_L` / `AN_Boss_Step_R` | **키 10 / 키 30** @30 (= 발끝 첫 닿음) | 걸음 접지 이벤트 | 11/17 로그 메모 |
| `A_P15_Parry` (v24, 60 Hz) ↔ `A_Boss_Atk_Slam` | (이벤트 아님 — 짝 기준) | 박성철 접촉 **f10** @60 = 보스 평타 **f44**(보스 프레임 = 내 프레임 + 34). 내 칼 그립에서 25 cm 점 · 보스 칼 가드에서 **30 cm** 점이 만난다(박성철 기준 접촉점 (왼 31.4, 앞 52.2, 높이 173.6) cm) | 패링 접촉 | `reports/park_parry_v24_20261117/measure.json` · 11/17 로그. 보스 평타는 겹침 해소판으로 교체 중이라 **f44 짝 기준이 유지되는지는 판이 나온 뒤 확인** |

## 2. 정본 JSON 제안값 (참고만 — 채택본과 맞는다는 근거 없음)
출처 `docs/design/gameplay_anim_set_v01.json` · `morden_moveset_v01.json`. 프레임은 **@30 격자**이고 채택본 길이와 다른 클립이 있다(걷기 시작 · 멈춤 · 점프 · 정면 피격 등 — `anim_table.md` 길이가 맞다). 구간은 [시작, 끝) 반열린.

| 클립 | 노티파이 · 구간 (@30) | 비고 |
|---|---|---|
| `A_P02_Move38` | `AN_Foot_R` @0 · `AN_Foot_L` @11 | 22f 기준 |
| `A_P08_JumpStart` | `AN_Jump_Launch` @1 | JSON 6f@30 ↔ 채택 0.283 s@60 (프레임 환산 필요) |
| `A_P10_JumpLand` | `AN_Land` @2 · `ANS_MoveCancel` [3, 10) | JSON 10f@30 ↔ 채택 0.483 s@60 |
| `A_P15_Parry` | `AN_Parry_Raise` @0 · `ANS_ParryWindow` [0, 6) (= [0, 12) @60, 0.2 초, 입력 즉시 · 선딜 없음) | 가드 완성 f4@30 (f8@60), 접촉 f10@60 |
| `A_P19_HitFront` | `Player_Hit` @0 · `ANS_MoveCancel` [10, 16) | JSON 16f@30. 지금 들어 있는 v04b 는 17키 · 30 Hz 라 격자가 같다 |
| `A_Boss_Death` | `Boss_Die` @0 · `AN_Death_Impact` @30 · @66 | 90f@30 = 채택 3.000 s@30 으로 길이 일치 |
| `A_Boss_Walk_Fwd` | `AN_Boss_Step_L` @8 · `AN_Boss_Step_R` @27 | 38f@30 = 채택과 길이 일치 |
| `A_Boss_Step_L` · `A_Boss_Step_R` | `AN_Boss_Step_L` @10 · `AN_Boss_Step_R` @30 | 40f@30 = 채택과 길이 일치 |
| `A_Boss_Turn_90_L` · `A_Boss_Turn_90_R` | `AN_Boss_Step_L` @10 · `AN_Boss_Step_R` @24 · `ANS_Boss_TrackOff` [0, 36) | 회전 구간(yaw 창) f4~30 |
| `A_Boss_Turn_180` | `AN_Boss_Step_L` @10 · `AN_Boss_Step_R` @42 · `ANS_Boss_TrackOff` [0, 54) | yaw 창 f4~48 |
| `A_Boss_Walk_Start` · `A_Boss_Walk_Stop` | 정본은 `Step_L` @12 / `Step_R` @6 (20f@30) — **채택본과 다름**, 1절의 값을 쓴다 | 채택본이 1.033 s · 0.967 s 로 더 길다 |
| `A_Boss_Idle_Combat` · `A_P01_Idle` | 없음 | 판정 구간 없음 |

## 3. 대기 클립의 정본 제안 (판이 나오면 다시 확인)
| 클립 | 정본 제안 (@30, 겹침 해소판과 맞는지 근거 없음) |
|---|---|
| `A_P12_Attack1` | `AN_Sword_Swing` @11.5 (칼끝 8 m/s 첫 프레임) · `ANS_HitWindow` [14, 18) · `ANS_InputBuffer` [24, 30) · `ANS_ComboWindow` [24, 30) |
| `A_P21_Death` | `Player_Die` @0 · `AN_Death_Impact` @40 |
| `A_Boss_Atk_Slam` | `AN_Boss_Tell` @0 · `AN_Boss_Swing` @14 · `AN_Boss_Stomp` @21 · `ANS_HitWindow` [21, 27) · `ANS_Boss_TrackOff` [12, 45) (45f@30 기준, 채택 1.700 s 와 불일치) |
| `A_Boss_Parried` | `AN_Boss_Parried` @0 · `ANS_Boss_Stagger` [0, 36) · `AN_Boss_Step_L` @6 (54f 기준) |
| `A_Boss_Dash_Telegraph` | `AN_Dash_Tell` @0 · `AN_Boss_Stomp` @12 · `AN_Dash_FlashStart` @30 · `AN_Dash_Launch` @42 · `ANS_Boss_TrackOff` [42, 43) |
| `A_Boss_Dash_Strike` (정본 이름 `Dash_Slash`) | `AN_Dash_Slash` @2 · `AN_Boss_Stomp` @4 · `ANS_HitWindow` [4, 7) (18f@60 기준) |
| `A_Boss_Dash_Recover` | `AN_Dash_Recover` @0 · `AN_Boss_Step_L` @10 · `AN_Boss_Step_R` @18 (24f 기준) |
| `A_Boss_Kneel_Idle` | 없음 — 이윤종 결정 |

## 4. 컷씬 · 소품 · 효과 이벤트 (이전 묶음 초안 유지 — 이번 묶음에 해당 클립 없음)
`AN_Dash_Grip`(돌진 예고 f0 — 한손 → 양손 시작, 왼손 IK 알파 커브 `Curve_IK_LeftHand` 와 연동) · 엔딩 클립(`AN_Sword_Plant` · `AN_Grip_Release` · `AN_Grip_Handle` · `AN_KingSword_Pull` · `AN_Resonance_Cue` · `AN_End_Hold`) · 넝쿨 · 낙석 이벤트는 해당 클립이 미제작이라 시각이 없다 — 없음. 커브 `Curve_IK_LeftHand`(0 = FK, 1 = 검에 붙음)는 제안이며 이윤종 쪽 클래스 일치 여부는 회신 대기.
