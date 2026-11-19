# 라이선스 (묶음 3, 11/19) — 묶음 2 표 + 이번에 추가된 항목

| 에셋 | 출처 | 라이선스 | 재배포 · 표기 |
|---|---|---|---|
| `SM_PlayerGreatsword`, `SM_KingSword` | **남융 자체 제작** (블렌더 + 파이썬 생성기, Claude 보조) | 자체 저작 (외부 자료 없음) | 제한 없음 (이윤종 저장소 보관 가능) |
| 검 재질 · 텍스처 (`M_Sword_V02`, `MI_PlayerSword_Blade`, `MI_Sword_Blade`, `MI_Sword_Bronze`, `MI_Sword_Leather`, `T_KingSword_EngraveMask_v02`) | **남융 자체 제작** (재질 그래프 + 파이썬으로 만든 각인 마스크). 외부 스캔 텍스처 없음 (uasset 참조 확인: 검 재질 계열은 `/Game/YOONG/` 안의 위 에셋과 `MPC_Ending` 만 참조) | 자체 저작 | 제한 없음 |
| 재질 매개변수 컬렉션 `MPC_Ending` | 자체 제작 (검 재질이 참조하는 UE 데이터 에셋) | 자체 저작 | 제한 없음 |
| 레벨 `L_Main` · `L_Tutorial_Blockout` · `L_Tutorial_Assembly_20261105` · `L_Arena_Art` · `L_Arena_Blockout` · `L_Env_Sky` (배치 · 블록아웃 · 조립. `L_Arena_HfProps_20261117` 은 아래 AI 소품 행) | 자체 제작 (배치 · 블록아웃) | 자체 저작 | 제한 없음 |
| 아레나 메시 (`Arena/Arcade` · `Floor` · `Mausoleum` · `SwordStand` · `Tomb`) | **남융 자체 제작** (블렌더 + 파이썬 생성기, Claude 보조) | 자체 저작 | 제한 없음 |
| 애도 석상 메시 · 텍스처 (`Arena/Statues` `SM_Arena_Statue_Mourner_*`, `T_Statue_1940128_*`, `T_Statue_195866_*`) | 클리블랜드 미술관(CMA) 애도상 3D 스캔 (Sketchfab 원본 obj) 을 가공 | CC0 Public Domain (다운로드 창: "Credit is not mandatory. Commercial use is allowed.") | 표기 불필요 · 기록 유지 (`assets/external/LICENSES.md` 10/14 15:17 행) |
| 석재 텍스처 `T_Kit_StoneA_*` | Poly Haven `large_sandstone_blocks` 를 가공 | CC0 1.0 | 표기 불필요 |
| 이끼 `T_Kit_Moss_*` | ambientCG `Moss001` 을 가공 | CC0 1.0 | 표기 불필요 |
| 석재 `T_Kit_StoneB_*` · 연철 `T_Kit_Iron_*` · 녹 줄 `T_Kit_RustStreak_*` · `T_Kit_MacroNoise` · `T_Kit_DetailN_Stone` · `T_Kit_Lichen_D` · `T_Arena_FloorMask` | 자체 절차 생성 (CPU 생성기) | 자체 저작 | 제한 없음 |
| 나무 `T_Kit_Wood_*` (`_D` · `_N` · `_ORM`) | Poly Haven `weathered_planks` 4K (`weathered_planks_diff_4k` · `nor_dx_4k` · `arm_4k`) 를 파생 없이 그대로 임포트 (https://polyhaven.com/a/weathered_planks) | CC0 1.0 | 표기 불필요 |
| 하늘 `Env/Sky` (`T_Env_Sky_kloppenheim_01`, v3 텍스처, `MI_Env_SkySphere`, `M_Env_SkySphere`) | Poly Haven `kloppenheim_01_puresky` HDRI 를 채도 · 합성 가공 | CC0 1.0 | 표기 불필요 |
| 석재 · 하늘 재질 인스턴스 · 마스터 (`Kit/Materials`) | 자체 제작 재질 그래프 (위 텍스처를 입힘) | 자체 저작 | 제한 없음 |
| 애니 전체 (`Characters/Park/Anims/*` · `Characters/Morden/Anims/*`, `anim_table.md` 의 21 에셋) · 스켈레톤 `SK_ParkSC_v04_ArmNull` · `SK_Morden_v05_wroot` · 기준 메시 `SK_BaseMesh_Park_v2_r3c_wroot_20261029` | **남융 자체 제작** (블렌더 + 파이썬으로 직접 키를 잡음, Claude 보조). 외부 모션 데이터를 싣지 않았다(구르기 곡선 참고용 CMU 모캡은 로컬 레퍼런스로만 쓰고 이 묶음에 없음) | 자체 저작 | 제한 없음 |
| 바닥 판석 면 텍스처 `T_FloorFaceV3_A_*` · `T_FloorFaceV3b_C_*` · `T_FloorFaceV3c_B_*` · `T_FloorFaceV3d_*` · `T_FloorFaceV3g_*` · `T_FloorFaceV3h_*` (3장 묶음 `_D_Array` 포함. 재질 `M_Arena_Floor_v3h` 가 읽는 것은 `T_FloorFaceV3h_D_Array`) | Poly Haven 4K 스캔 3종을 크롭·채도 · 휘도 · 대비 조정·패치 합성으로 가공한 파생본 (A = `large_grey_tiles` 저자 Rob Tuytel · https://polyhaven.com/a/large_grey_tiles / B = `stone_pavers` 저자 Amal Kumar · https://polyhaven.com/a/stone_pavers / C = `worn_tile_floor` 저자 Dimitrios Savva · https://polyhaven.com/a/worn_tile_floor). 가공 경로: `tools/floor_face_texture_v3.py` → `_v3b/_v3c.py` → `floor_v3d_inputs_20261026.py` → `floor_v3g_textures_20261027.py` → `floor_v3h_textures_20261027.py`. 근거: 작업 저장소 `assets/external/LICENSES.md` 「바닥 룩데브 CC0 4K PBR 세트」 (2026-10-22) | CC0 1.0 | 표기 불필요 |
| 바닥 흙 텍스처 `T_FloorSoilV3b_D` · `T_FloorSoil_N` | Poly Haven `brown_mud_rocks_01` 2K (`diff` 는 채도 0.75 로 낮춘 사본, `nor_dx` 는 그대로) (https://polyhaven.com/a/brown_mud_rocks_01). 저자: 근거 없음 (`assets/external/LICENSES.md` 에 저자 기록 없음) | CC0 1.0 | 표기 불필요 |
| 바닥 줄눈 거리 지도 `T_FloorJointDist_v3g` | 자체 절차 생성 (바닥 판석 레이아웃 생성기 시드 2026 의 판석 윤곽에서 `tools/floor_v3g_jointdist_map_20261027.py` 가 계산. 외부 자료 입력 없음) | 자체 저작 | 제한 없음 |
| 문서 (`root_motion_curves_v01.md` 등) | 자체 | | |

## 이번 묶음에서 추가된 항목

| 에셋 | 출처 | 라이선스 | 재배포 · 표기 |
|---|---|---|---|
| **AI 생성 3D 소품 `Kit/HfProps_20261117/*` (`SM_Shared_*` 14종 + 석재 재질 · 텍스처 + 까마귀 리그)와 레벨 `L_Arena_HfProps_20261117`** | **Higgsfield AI 로 생성**(글 프롬프트 → Nano Banana Pro 이미지 → Tripo H3.1 이미지→3D, 11/17, Higgsfield Plus 계정 경유). 남의 사진 · 스캔은 입력하지 않았다. 원본 GLB 14개(약 953 MB)는 저장소에 커밋하지 않았다(`assets/external/higgsfield_20261117/manifest.json`) | **상업 이용 약관 미확인 — 출시 전 확인 필요.** Higgsfield 도움말 기준으로는 출력의 상업 이용 제한이 없고 귀속 표기가 불요하다고 읽었으나, **약관 원문을 직접 읽지 못했고 Tripo 업스트림 약관이 적용되는지도 확인하지 못했다.** Steam 콘텐츠 설문에서 사전 생성 AI 콘텐츠 신고 대상일 수 있다 | 약관 확인 전에는 이 소품을 출시 빌드에 쓰는 것을 확정하지 않는다. 이윤종 쪽에서 레벨 `L_Arena_HfProps_20261117`(`L_Main` 의 하위 레벨 5번째)을 빼도 다른 에셋은 영향이 없다 |
| 튜토리얼 구조물 `Tutorial/Meshes/SM_Tut_*` (37 패키지) · 원경 `Arena/Backdrop` (16) · 연석 `Arena/Curb` (2) · 잔해 `SM_Arena_Rubble_Far_*` · 새로 맵 닫힘에 들어온 `Arena/Arcade` · `Arena/Floor` · `Arena/Materials` 파일들 | 블렌더 + 파이썬 생성기로 만든 자체 제작으로 기록돼 있으나, **이 묶음을 만들 때 개별 메시의 출처 기록(`assets/external/LICENSES.md`)을 하나씩 대조하지는 않았다.** 일부 석재 · 바위 계열은 Poly Haven CC0 모델이 후보로 기록돼 있다 | 자체 저작 / CC0 로 추정 — 대조 결과(`assets/external/LICENSES.md`): 낙석 `SM_Tut_Rock_*` = Poly Haven `boulder_01` · `namaqualand_boulder_05` · `namaqualand_boulder_06`, 잔해 `SM_Arena_Rubble_*` = `rock_moss_set_01`, 모두 CC0 로 기록. 나머지(튜토리얼 구조물 · 원경 · 연석 · 맵 닫힘 파일)는 개별 출처 기록이 없다 — 이윤종 확인 필요가 아니라 출시 전 남융 확인 | 확인 전까지 표기 불필요로 본다 |
| 모르덴 기준 메시 `SK_Morden_v05_wroot` (+`_Skeleton`) | 자체 제작 (베이스 메시 `SK_BaseMesh_Morden_v2_r3b` 에서 `weapon_root` 추가) | 자체 저작 | 제한 없음 |
| 문서 `root_plan_start_v19.json` · `root_plan_stop_v22.json` 등 | 자체 | | |

- 이번 묶음 드라이런(11/19, 368 패키지)에는 `VFX/` 폴더 · 소리 · Niagara 에셋이 없다. **Splice · Sonniss 파생 소리 · 비 CC0 참고 자료 · Fab "AI usage No" 자료(예: Niagara Examples 팩)는 들어 있지 않다.** CMU 모캡 · 100STYLE BVH 같은 재배포 제한 자료도 싣지 않았다.
- **전달하면 안 되는 것으로 표시된 자료**(`_references_private`, Splice · Sonniss 파생, CMU 모캡 원본, Fab "AI usage No" 팩)는 이 묶음에 없다.
- 엔진 콘텐츠(`/Engine/BasicShapes`, `WorldGridMaterial` 등)는 받는 쪽 엔진의 것을 참조(재배포 아님).
- 원본 목록의 단일 출처: `assets/external/LICENSES.md`. 이번 묶음 에셋에 해당하는 행만 위에 옮겼다.
