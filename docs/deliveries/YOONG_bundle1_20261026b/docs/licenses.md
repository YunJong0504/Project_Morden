# 라이선스 (이번 묶음)

| 에셋 | 출처 | 라이선스 | 재배포 · 표기 |
|---|---|---|---|
| `SM_PlayerGreatsword`, `SM_KingSword` | **남융 자체 제작** (블렌더 + 파이썬 생성기, Claude 보조) | 자체 저작 (외부 자료 없음) | 제한 없음 (이윤종 저장소 보관 가능) |
| 검 재질 · 텍스처 (`M_Sword_V02`, `MI_PlayerSword_Blade`, `MI_Sword_Blade`, `MI_Sword_Bronze`, `MI_Sword_Leather`, `T_KingSword_EngraveMask_v02`) | **남융 자체 제작** (재질 그래프 + 파이썬으로 만든 각인 마스크). 외부 스캔 텍스처 없음 (uasset 참조 확인: 검 재질 계열은 `/Game/YOONG/` 안의 위 에셋과 `MPC_Ending` 만 참조) | 자체 저작 | 제한 없음 |
| 재질 매개변수 컬렉션 `MPC_Ending` | 자체 제작 (검 재질이 참조하는 UE 데이터 에셋) | 자체 저작 | 제한 없음 |
| 레벨 `L_Main` · `L_Tutorial_Blockout` · `L_Arena_Art` · `L_Arena_Blockout` · `L_Env_Sky` | 자체 제작 (배치 · 블록아웃) | 자체 저작 | 제한 없음 |
| 아레나 메시 (`Arena/Arcade` · `Floor` · `Mausoleum` · `SwordStand` · `Tomb`) | **남융 자체 제작** (블렌더 + 파이썬 생성기, Claude 보조) | 자체 저작 | 제한 없음 |
| 애도 석상 메시 · 텍스처 (`Arena/Statues` `SM_Arena_Statue_Mourner_*`, `T_Statue_1940128_*`, `T_Statue_195866_*`) | 클리블랜드 미술관(CMA) 애도상 3D 스캔 (Sketchfab 원본 obj) 을 가공 | CC0 Public Domain (다운로드 창: "Credit is not mandatory. Commercial use is allowed.") | 표기 불필요 · 기록 유지 (`assets/external/LICENSES.md` 10/14 15:17 행) |
| 석재 텍스처 `T_Kit_StoneA_*` | Poly Haven `large_sandstone_blocks` 를 가공 | CC0 1.0 | 표기 불필요 |
| 이끼 `T_Kit_Moss_*` | ambientCG `Moss001` 을 가공 | CC0 1.0 | 표기 불필요 |
| 석재 `T_Kit_StoneB_*` · 연철 `T_Kit_Iron_*` · 녹 줄 `T_Kit_RustStreak_*` · `T_Kit_MacroNoise` · `T_Kit_DetailN_Stone` · `T_Kit_Lichen_D` · `T_Arena_FloorMask` | 자체 절차 생성 (CPU 생성기) | 자체 저작 | 제한 없음 |
| 나무 `T_Kit_Wood_*` (`_D` · `_N` · `_ORM`) | Poly Haven `weathered_planks` 4K (`weathered_planks_diff_4k` · `nor_dx_4k` · `arm_4k`) 를 파생 없이 그대로 임포트 (https://polyhaven.com/a/weathered_planks) | CC0 1.0 | 표기 불필요 |
| 하늘 `Env/Sky` (`T_Env_Sky_kloppenheim_01`, v3 텍스처, `MI_Env_SkySphere`, `M_Env_SkySphere`) | Poly Haven `kloppenheim_01_puresky` HDRI 를 채도 · 합성 가공 | CC0 1.0 | 표기 불필요 |
| 석재 · 하늘 재질 인스턴스 · 마스터 (`Kit/Materials`) | 자체 제작 재질 그래프 (위 텍스처를 입힘) | 자체 저작 | 제한 없음 |
| 문서 (`root_motion_curves_v01.md` 등) | 자체 | | |

- 이번 묶음에는 **Splice · Sonniss 파생 소리 · 비 CC0 참고 자료 · Fab "AI usage No" 자료가 들어 있지 않다.** (10/26 빌더 목록 137개 패키지 대조: 소리 · Niagara 에셋 없음)
- 엔진 콘텐츠(`/Engine/BasicShapes`, `WorldGridMaterial` 등)는 받는 쪽 엔진의 것을 참조 (재배포 아님).
- 원본 목록의 단일 출처: `assets/external/LICENSES.md`. 이번 묶음 에셋에 해당하는 행만 위에 옮긴다.
