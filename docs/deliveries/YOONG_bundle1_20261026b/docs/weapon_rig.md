# 무기 / 리그

> 이번 묶음에는 스켈레톤 · 리그가 들어 있지 않다. 검 소켓이 어떤 리그 기준에서 나왔는지, 어떻게 붙이는지를 알려 주는 문서다.

## 단위 · 축 · 스케일
- 길이: 블렌더 m -> UE cm (x100). 검 FBX: UnitScaleFactor 1 · 노드 변환 없음 · 소켓 상대 배율 **1**.
- 검 로컬 축: +Z = 칼끝, 원점 = 가드 중심. 소켓 값은 `sockets_table.md`.
- 최종 스케일: 박성철 대검(v0.6) 1.300 m, 왕의 검(v0.7) 1.950 m (탈취 후에도 그대로). 왕의 검 v0.7 = 박성철 v0.6 의 정확한 x1.5.

## 본 계층 (우리 자체 스켈레톤 `GameSkel`, 에픽 마네킹 본 이름 규칙 — 5.7.4 마네킹과의 일치는 [미검증])
`root` -> `pelvis` -> `spine_01..05` -> `neck_01..02` -> `head` / `clavicle_l,r` -> `upperarm` -> `lowerarm` -> `hand_l,r` -> 손가락 3마디 x5 / `thigh` -> `calf` -> `foot` -> `ball`; IK 본 `ik_foot_root` `ik_foot_l,r` `ik_hand_root` `ik_hand_l,r`; 검 전용 본 **`weapon_root`** (deform 켬 · 웨이트 없음, `sword_ctrl` 쌍둥이).
이번 묶음에는 이 스켈레톤이 없고 이윤종 쪽은 템플릿 마네킹을 쓴다.

## 부착 대상 본 (10/20 융님 결정)
- 손에 든 동작용 소켓 **`weapon_r`** (`hand_r` 자식) 유지 + 모든 클립에 **`weapon_root`** 트랙을 구워 넣고, 게임 ABP 는 검을 `weapon_root` 에 붙이는 것으로 통일 (칼이 손을 떠나는 모르덴 기상 · 엔딩 칼 꽂기 포함).
- 이윤종 쪽 현재는 `hand_r` 임시 부착. 클립이 오기 전에는 `hand_r` + 검 소켓 오프셋 시험만 가능. [[채움: 이윤종 ABP 확인 결과]]

## 왼손 IK 기준
- 검이 마스터(`sword_ctrl` / `weapon_root`). 두 손 IK 목표가 검의 `Grip_R` / `Grip_L` 을 Copy Transforms 로 따라가 양손 파지가 구조로 고정된다. 박성철은 모든 구간 양손, 모르덴은 평소 한손 + 돌진 구간(예고 f2~f10 에 0 -> 1, 회수 f12~f20 에 1 -> 0)만 양손.
- UE 의 왼손 IK(Two Bone IK / 커브 `Curve_IK_LeftHand`)는 **안전망**: 블렌더에서 두 손 모두 굽혀 나오므로 소켓 오차 보정용으로만 둔다.
- 손은 그립 구간 안만 (가드 · 폼멜 · 칼날 금지), 엄지는 손가락 위를 덮어 잠금. 손 프리셋 `blender/anim/hand_power_grip_preset_v8b.json`.

## 추가 플러그인 의존성
- 이번 묶음 에셋 기준: `MANIFEST.json` `plugins.required_by_assets` (자동 역산). 검 · 재질 · 블록아웃 레벨은 엔진 기본 모듈만 쓸 것으로 예상 (10/26 빌더 확인: 필요 플러그인 없음, 엔진 기본 모듈만).
- 캐릭터 · 애니 묶음에서는 ControlRig · RigVM(기본 켜짐), FullBodyIK(기본 꺼짐) 가능성 — 그때 매니페스트에 적는다.
