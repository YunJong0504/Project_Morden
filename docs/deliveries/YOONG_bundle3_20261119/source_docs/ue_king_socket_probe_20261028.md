# 왕의 검 소켓 변경 UE 재반입·프로브 (2026-10-28 14:12~14:14, UE 줄)

근거: 블렌더 줄 f2d11f1 (`reports/morden_hand_t20_20261028.md` 3절) — 모르덴 오른손 R20° 프리셋 v8b_morden_t20, `Grip_R` −0.0852 → **−0.1084 m**, `Grip_L` −0.28627 m 불변, FBX `assets/export/props/v07_king15/SM_KingSword.fbx` 재내보내기(sha256 461dbe65…, 862,140 byte, 옛 판 `_old/SM_KingSword_v07b_sockets-0.0852.fbx`).
UE 5.7.4 YOONG GUI(맵 Lvl_ParkSC_Pilot, L_Main 안 염), `unreal/import_swords_v02.py`의 `imp_sword` → `gate_import` 사용. 같은 경로 `/Game/YOONG/Props/Swords/SM_KingSword` 덮어쓰기. HEAVY_UE 잠금 14:12 start / 14:13 end.

## 결론: 전부 PASS (실패 0)

| # | 항목 | 기대 | UE 실측 | 판정 |
|---|---|---|---|---|
| 1 | 반입 전 grip_R (옛 판 확인) | −8.52 cm | −8.52 cm | 기준 확인 |
| 2 | FBX sha256 | 461dbe657b46…95fa8 | 같음 (`sha_all` OK) | PASS |
| 3 | FBX 순수 게이트 A1~A6·B1·B2 | 통과 | 통과 (UnitScaleFactor 1, 예측 소켓 배율 1) | PASS |
| 4 | **grip_R 위치** | (0, 0, **−10.84**) cm | (0.0, 0.0, **−10.84**) | **PASS** (오차 0.000) |
| 5 | **grip_L 위치** | (0, 0, −28.627) cm | (0.0, 0.0, −28.627) | PASS |
| 6 | guard | (0, 0, 0) | (0, 0, 0) | PASS |
| 7 | tip | (0, 0, 153.0) | (0, 0, 153.0) | PASS |
| 8 | pommel | (0, 0, −42.0) | (0, 0, −42.0) | PASS |
| 9 | 소켓 회전(roll,pitch,yaw) 5개 | 0 | 0 (−0.0 표기) | PASS |
| 10 | 소켓 상대 배율 5개 | (1,1,1) | (1,1,1) | PASS |
| 11 | 소켓 이름 5개 | grip_R·grip_L·guard·tip·pommel | 모두 `find_socket` 으로 찾힘 | PASS |
| 12 | 메시 경계 | X −14.10~15.98, Y ±2.81, Z −42~153 | 같음(`bounds` 최대 오차 0.000 cm) | PASS |
| 13 | 재질 슬롯 3개 유지 | Kit_Iron→MI_Sword_Blade, Kit_Bronze→MI_Sword_Bronze, Kit_Leather→MI_Sword_Leather | 반입 전·후 동일 | PASS |
| 14 | Nanite·LOD·UV·정점색 | Nanite 켬·LOD 1·UV 2채널·정점색 있음 | 같음(정점 1026, 라이트맵 좌표 색인 1) | PASS |
| 15 | 콜리전(UCX) | 반입 전과 동일 | convex 0 / simple 0 → 0 / 0 (이 에셋은 원래 UCX 없음, 스크립트 설계가 "콜리전 자동 끔") | PASS(전후 동일) |
| 16 | 저장·더티 | 더티 0 | `checkpoint` saved=1 save_ok, dirty_left 0 | PASS |

블렌더 쪽 값: `blender/kit/build_king_v07.py` `SOCKETS_V07 = grip_R −0.1084, grip_L −0.28627, guard 0, tip 1.53, pommel −0.42` (m, ×100 = cm). 블렌더 열린 파일은 모르덴 키포즈 작업 사본이라 소켓 빈 객체를 직접 읽지 않고, 내보낸 FBX 를 순수 파서(`tools/sword_fbx_gates.py`)로 다시 읽은 값(grip_R −10.84, grip_L −28.627)과 UE 값을 대조했다.

## 부착 사용처 점검 (이 소켓을 쓰는 곳이 있는가)
| 대상 | 결과 | 판정 |
|---|---|---|
| 에셋 레지스트리 참조자(`SM_KingSword`) | 컷씬 애니매틱 레벨 시퀀스 7개뿐(`LS_Ending_Animatic`·`LS_Ending_E6_Animatic`·`LS_Entry_Animatic_C`·`_C_B`·`_C_v06_kA/kB/kC`). Blueprint·애니 BP·스켈레탈 메시 참조 0 | 확인 |
| 애니매틱 시퀀스의 검 위치 | 소켓 부착이 아니라 `seq_common.KING_GRIP_R_FROM_GUARD_M`/`KING_HAND_SHIFT_M` 상수로 계산한 월드 변환. `reload_cutscene` 이 이 상수를 0.1084 / 0.1616 으로 단정해 통과(10/22 롱소드 파지 때부터 그 값 — 이미 새 소켓과 같은 값) | PASS (시퀀스 재빌드 불필요) |
| `BP_Morden_M1a` (`/Game/YOONG/Characters/Boss`) | 컴포넌트: 캡슐·화살표·이동·CharacterMesh0 뿐, 검 컴포넌트 없음 | 해당 없음 |
| 모르덴 스켈레톤 `SK_Morden_v04_ArmNull` | 본 70개, `hand_r`·`hand_l` 있음, **`weapon_r`·`weapon_root` 소켓/본 없음**, 메시 소켓 0개. 왕의 검을 붙이는 쪽 자원이 아직 없음 | 해당 없음(주의 항목) |
| 박성철 파일럿 레벨 `Lvl_ParkSC_Pilot` | `SkeletalMeshActor_0`(SK_ParkSC_v04_ArmNull, `weapon_root`·`hand_r` 있음)에 붙은 것은 **SM_PlayerGreatsword**(왕의 검 아님) | 영향 없음 |

## 주의·다음 단계
- 모르덴 스켈레톤에는 `weapon_root` 본이 없다(박성철 v04 에만 10/28 `ab344ee` 에서 추가). 모르덴 클립을 UE 에 반입할 때 `weapon_root` 를 같은 방식으로 넣고, 왕의 검을 `weapon_root` 에 붙인 뒤 `grip_R` 이 `hand_r` 손바닥 자리에 오는지(월드 거리) 확인하는 프로브가 그때 필요하다. 지금은 부착 대상이 없어 실제 부착 해석 시험은 하지 못했다(액터 생성·삭제 규칙 때문에 일부러 안 만듦).
- `reports/king_sword_v07b_20261026/stats.json` 의 sha 가 FBX 와 다르다(`stats_match False`) — 블렌더 줄이 재내보내기 뒤 통계를 갱신하지 않음. 반입을 막지 않으며 블렌더 줄에 알린다.
- YOONG 저장소 커밋 `04e5bb4` (`SM_KingSword.uasset` 만). `L_Main.umap` 변경분(이미 더러움)과 `_Test/MI_Test_VCProbe_v3f`·`M_Test_VCProbe_v3f` 는 내 것이 아니라 커밋하지 않았다.

Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
