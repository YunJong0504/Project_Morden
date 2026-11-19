# 무기 / 리그 (묶음 3, 11/19)

> 이번 묶음에는 박성철 스켈레톤 `SK_ParkSC_v04_ArmNull_Skeleton`(클립 트랙 71본, `weapon_root` 포함)과 모르덴 스켈레톤 `SK_Morden_v05_wroot_Skeleton`(클립 트랙 71본, `weapon_root` 포함)이 둘 다 들어 있다. 묶음 2 의 "모르덴 스켈레톤에는 `weapon_root` 가 없다"는 옛 설명이다.

## 단위 · 축 · 스케일
- 길이: 블렌더 m → UE cm (x100). 검 FBX: UnitScaleFactor 1 · 노드 변환 없음 · 소켓 상대 배율 **1**.
- 검 로컬 축: +Z = 칼끝, 원점 = 가드 중심. 소켓 값은 `sockets_table.md`.
- 최종 스케일: 박성철 대검(v0.6) 1.300 m, 왕의 검(v0.7b) 1.950 m (박성철 v0.6 의 정확한 x1.5, 탈취 후에도 그대로).

## 스켈레톤 · 메시 (임시 — 뼈대 기준)
| 캐릭터 | 스켈레톤 (애니가 걸린 것) | 기준 메시 | 비고 |
|---|---|---|---|
| 박성철 | `/Game/YOONG/Characters/ParkSC_Pilot_v04/SK_ParkSC_v04_ArmNull_Skeleton` — 클립 트랙 71본(`weapon_root` 포함), 망토 클립 89트랙 | `/Game/YOONG/Characters/Park/BaseMesh_r3c/SK_BaseMesh_Park_v2_r3c_wroot_20261029` — 옷 · 장비 없는 기본 몸, 89본, 재질 WorldGridMaterial, 메시 소켓 0, 피직스 에셋 없음 | `SK_ParkSC_v04_ArmNull`(파일럿 기본 몸 메시)도 같이 들어 있다 |
| 모르덴 | `/Game/YOONG/Characters/Morden/SK_Morden_v05_wroot_Skeleton` — 클립 트랙 71본(`weapon_root` 포함) | `/Game/YOONG/Characters/Morden/SK_Morden_v05_wroot` — 갑옷 없는 몸, 119본, WorldGridMaterial, 메시 소켓 0, 피직스 없음, 바운드 반길이 (122.7, 27.8, 134.9) cm | UE 메시는 119본이고 클립은 71본 트랙이다 |

- **최종 캐릭터 모델은 없다.** 둘 다 임시다. 이 메시들을 참조하는 BP · 레벨이 없다(게임 BP `BP_Player_M1a` · `BP_Morden_M1a` 는 에픽 마네킹만 쓴다). 옷 · 갑옷 후보 메시는 이 묶음에 없다.
- **피직스 에셋 없음.**
- 본 계층(우리 자체 스켈레톤 `GameSkel`, 에픽 마네킹 본 이름 규칙 — 5.7.4 마네킹과의 일치는 [미검증]): `root` → `pelvis` → `spine_01..05` → `neck_01..02` → `head` / `clavicle_l,r` → `upperarm` → `lowerarm` → `hand_l,r` → 손가락 3마디 x5 / `thigh` → `calf` → `foot` → `ball`; IK 본 `ik_foot_root` `ik_foot_l,r` `ik_hand_root` `ik_hand_l,r`; 검 전용 본 **`weapon_root`**(deform 켬 · 웨이트 없음). **IK 신축은 끄고 내보냈다.**

## 칼 부착
- 칼 메시는 **본 `weapon_root` 에 직접 부착**한다(Snap To Target, 상대 변환 0, 스케일 1). 박성철 · 모르덴 같다. 박성철 스켈레톤 · 메시에는 **소켓이 0개**다(11/18 UE 측정) — 묶음 2 문서가 말한 `weapon_r`(`hand_r` 자식) 소켓은 UE 에 없다. 모든 클립에 `weapon_root` 트랙이 구워져 있어 칼이 손을 떠나는 동작(모르덴 기상 · 엔딩 칼 꽂기 등)도 같은 방식이다.
- 이윤종 쪽 현재는 `hand_r` 임시 부착(묶음 2 시점 기준). 클립이 오기 전에는 `hand_r` + 검 소켓 오프셋 시험만 가능. 이윤종 확인 필요: 이윤종 쪽 ABP 가 지금도 `hand_r` 임시 부착인지.
- 참고: 갑옷 모르덴 후보 메시 `SK_Boss_Morden_C9_v07` 에는 메시 소켓 5개(`grip_L` `grip_R` `guard` `pommel` `tip`)가 부모 본 `weapon_root` 로 달려 있다 — 이 메시는 묶음에 넣지 않았다. 기준 메시 `SK_Morden_v05_wroot` 는 메시 소켓이 0 이다.

## 왼손 IK 기준
- 검이 마스터(`sword_ctrl` / `weapon_root`). 두 손 IK 목표가 검의 `grip_R` / `grip_L` 을 따라가 양손 파지가 구조로 고정된다. **박성철은 모든 구간 양손**, **모르덴은 평소 오른손 한 손 + 돌진 3부작(예고 · 일격 · 회수)만 양손** — 정본 계획은 예고 f2~f10 에 0 → 1, 회수 f12~f20 에 1 → 0(@30, 돌진 클립이 대기 중이라 최종 프레임은 판이 나온 뒤 확인).
- UE 의 왼손 IK(Two Bone IK / 커브 `Curve_IK_LeftHand`)는 **안전망**: 블렌더에서 두 손 모두 굽혀 나오므로 소켓 오차 보정용으로만 둔다.
- 손은 그립 구간 안만(가드 · 폼멜 · 칼날 금지), 엄지는 손가락 위를 덮어 잠금. 손 프리셋 `blender/anim/hand_power_grip_preset_v8b.json`(모르덴은 `…_v8b_morden.json`). 쥔 손이 폼멜과 닿는 접촉(꽂은 칼을 두 손으로 쥐는 컷씬 등)은 '쥔 손 예외'로 판정했다.

## 칼–몸 메시 간격 기준
- 한도는 **UE 가 실제 쓰는 몸 · 칼 메시 기준 2 cm 이상**(11/18 확정, `tools/mesh_clearance_check.py --body ue`). 블렌더의 평가용 마네킹 · 큰 칼 시트 기준 수치와 다르다. 박성철은 UE 쪽 메시가 옷 없는 기본 몸이라 **참고값**이다.

## 추가 플러그인 의존성
- 이번 묶음 에셋 기준: `MANIFEST.json` `plugins.required_by_assets` (빌더가 자동 역산). 묶음 2 시점에는 `AnimationData` · `ControlRig`(둘 다 기본 켜짐)였다. 이번 빌더 드라이런(11/19) 결과: `AnimationData`(기본 켜짐) · `ControlRig`(기본 켜짐).
- FullBodyIK(기본 꺼짐) 가능성 — 이번 에셋에서 요구하는지는 MANIFEST 로 확인.
