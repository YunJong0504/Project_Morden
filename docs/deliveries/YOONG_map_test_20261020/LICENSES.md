# LICENSES — YOONG_map_test_20261020 에 들어 있는 외부 자료

기준: 남융 저장소 `assets/external/LICENSES.md`(2026-10-14~16 기록)에서 **이 묶음에 실제로 들어간 항목만** 옮겼다. CC0 는 출처 표기가 필수가 아니다. 상업(Steam) 배포 가능 여부도 같은 기록을 따른다. 아래 "쓰이는 곳"의 텍스처-원본 대응은 남융의 설계서(`material_style_sheet_v1`)를 따랐다.

## 이 묶음에 포함된 자료

| 자료 | 출처 | 라이선스 | 이 묶음에서 쓰이는 곳 |
|---|---|---|---|
| Poly Haven HDRI `kloppenheim_01_puresky` (8k를 4k로 축소, 채도 55% 파생본 포함) | https://polyhaven.com/a/kloppenheim_01_puresky | **CC0** (https://polyhaven.com/license) | `Content/YOONG/Env/Sky/T_Env_Sky_kloppenheim_01`, `T_Env_Sky_kloppenheim_01_sat055` (하늘 구 `M_Env_SkySphere`) |
| Poly Haven 텍스처 `large_sandstone_blocks` (4k) | https://polyhaven.com/a/large_sandstone_blocks | **CC0** | `Kit/Textures/T_Kit_StoneA_*` 및 이를 바탕으로 만든 석재 텍스처(`T_Kit_StoneB_*`) |
| Poly Haven 텍스처 `weathered_planks` | https://polyhaven.com/a/weathered_planks | **CC0** | `Kit/Textures/T_Kit_Wood_*` (목재 재질, 원본 대응은 기록상 추정) |
| ambientCG 텍스처 `Moss001` | https://ambientcg.com/a/Moss001 | **CC0 1.0** (https://docs.ambientcg.com/license/) | `Kit/Textures/kit_v04/T_Kit_Moss_*` (이끼층) |
| 클리블랜드 미술관(CMA) 애도상 3D 스캔 1940.128, 1958.66 (Sketchfab) | https://sketchfab.com/models/b92f9560e7e44a87abb82401d1bb8578 , https://sketchfab.com/models/0d89139b17024e378f2882e575531e08 | **CC0 Public Domain** (다운로드 창 표기: 출처 표기 의무 없음, 상업 이용 가능) | `Arena/Statues/SM_Arena_Statue_Mourner_*` 와 `T_Statue_1940128_*`, `T_Statue_195866_*` |
| Epic Games 서드퍼슨 템플릿 마네킹 (`OPTIONAL_Epic_Mannequins` 안에만 있음, 선택) | Unreal Engine 서드퍼슨 템플릿 | Epic 의 Unreal Engine 사용 약관 적용 (엔진과 함께 쓰는 콘텐츠) | `Characters/Mannequins` 24 패키지 |

직접 제작(외부 자료 아님): 녹 줄무늬 데칼(`T_Kit_RustStreak_*`), 연철 텍스처(`T_Kit_Iron_*`, 절차 생성), 지의류·바닥 마스크 등 절차 생성 텍스처, 모든 아레나·영묘·아케이드·묘 메시(블렌더 제작).

## 이 묶음에 포함되지 않은 것 (참고)

- **Fab "Niagara Examples" 팩** (Epic, Fab Standard License, 생성형 AI 입력 사용 금지 표기): 남융 프로젝트에서 이미 삭제됐고 이 묶음에 없다. `VFX` 폴더가 없고, 포함된 어느 패키지에도 `/Niagara` 참조가 없다 [측정].
- Sonniss GDC·Freesound 등 오디오 자료: 이 묶음에 소리 에셋이 없다.
- 안 쓰는 하늘 HDRI(`scythian_tombs_puresky`, `industrial_sunset_puresky`)와 CC0 후보로만 받은 모델(boulder 등): 이 묶음의 레벨이 참조하지 않아 제외했다.

## 상세 기록

원본 표(받은 날짜, 사용처, 파일 크기 등)는 남융 저장소 `assets/external/LICENSES.md` 에 있다. 의문이 있으면 남융에게 요청한다.
