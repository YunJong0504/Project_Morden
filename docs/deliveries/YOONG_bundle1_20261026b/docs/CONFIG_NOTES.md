# CONFIG_NOTES — 차이만

원칙(회신 8절): **필요한 설정 키의 차이만.** ini 전체 덮어쓰기와 PC 전용 설정 이전은 하지 않는다. 적용은 이윤종이 한다.
이미 반영 확인된 것(회신 6.3절): `r.RayTracing=False`, `r.Lumen.HardwareRayTracing=False`, `r.LocalFogVolume.GlobalStartDistance=50`, `r.LocalFogVolume.RenderIntoVolumetricFog=0`, `r.Lumen.CachedLightingPreExposure=-2`, Substrate · Lumen · VSM · DX12/SM6 일치. 아래는 **그 밖에 우리가 쓰는데 이윤종 쪽에 없을 수 있는 것** — 10/26 에 이윤종 ini 사본과 대조해 "이윤종 쪽 현재값" 칸을 정한다. 이윤종 쪽 값은 대조 전까지 비워 둔다(추정해 적지 않는다).

| 키 (파일 · 섹션) | 우리 값 | 이윤종 값 | 구분 | 영향 | 근거 |
|---|---|---|---|---|---|
| `r.Nanite.Tessellation` (Nanite 변위, 바닥 룩데브) | **1** (변위 재질을 쓸 때. 10/23 실측 확인값 — `reports/nanite_disp_verify_20261023.md`; 이 UE 에는 `r.Nanite.AllowTessellation` 변수가 없고 실제 스위치는 `r.Nanite.Tessellation`). YOONG ini 에는 아직 없음 | [[채움]] | 이번 묶음에 변위 재질이 없으면 **참고**, 있으면 필수 | 켜져 있어야 Nanite 변위가 보임. 꺼지면 평평하게 보임. 켬/끔 비교로 판석 윗면 · 줄눈 단차는 켰을 때만 생기는 것을 확인, GPU 프레임 +0.42~0.59 ms (3회, 근접 60 cm 패치 화면, 144fps 예산 6.94 ms 대비 약 7%) | UE 5.7.4 에디터 실측 `reports/nanite_disp_verify_20261023.md` (실제 아레나 전체 합은 미측정) |
| Nanite 변위 비용 상한 변수 (변위 최대 오차 · 밀도 등) | [[채움]] | [[채움]] | 참고 | 144fps 예산(6.94 ms) | 바닥 룩데브 측정 `reports/nanite_disp_verify_20261023.md` (변위 비용 측정만, 상한 변수는 아직 조정 안 함) |
| `r.Lumen.TraceMeshSDFs=0` (RendererSettings) | 0 | [[채움]] | 권장 | Lumen 추적 방식(싼 쪽) | `asset_handoff_procedure.md` 2.1절 |
| `r.GenerateMeshDistanceFields=True` | True | [[채움]] | 필수 | 소프트웨어 Lumen · 거리장 | 같음 |
| `r.DefaultFeature.AutoExposure.ExtendDefaultLuminanceRange=True` | True | [[채움]] | 권장 | 노출 범위 해석 — 다르면 같은 조명이 다르게 읽힐 수 있음 | 같음 |
| `r.DefaultFeature.LocalExposure.HighlightContrastScale` / `ShadowContrastScale` | 0.8 / 0.8 | [[채움]] | 참고 | 톤 | 같음 |
| `r.LumenScene.SurfaceCache.CardCaptureRefreshFraction` | 0 (우리 쪽) | 미반영 (회신: 런타임 재질 변경 검증 필요) | 참고 | 반영 안 해도 됨 | 회신 6.3절 |
| 노출 방식 | 무단위: Manual · 보정 0 · Apply Physical Camera Exposure 끔 (PPV) | [[채움]] | 필수(룩) | 같은 조명 값이 같은 밝기로 | CLAUDE.md 바닥 안개·노출 단위 |
| `GameDefaultMap` / `EditorStartupMap` (DefaultEngine `[/Script/EngineSettings.GameMapsSettings]`) | `/Game/YOONG/Maps/L_Main.L_Main` | [[채움]] | 아레나 포함으로 **필수**(시작 맵이 `L_Main`이어야 하위 4개가 한꺼번에 뜬다). 이윤종 시작 맵과 합치는 방법은 이윤종 선택(상위 레벨에 `Add Existing`으로 붙여도 됨 — 4절) | 아레나가 안 보이거나 튜토리얼만 열림 | `asset_handoff_procedure.md` |
| `MapsToCook` (DefaultGame `[/Script/UnrealEd.ProjectPackagingSettings]`) | `L_Main` · `L_Tutorial_Blockout` · `L_Arena_Blockout` | [[채움]] | 패키징 때만. **`L_Arena_Art` · `L_Env_Sky` 는 아직 목록에 없다**(소프트 참조 스트리밍 하위 레벨은 쿡 때 직접 지정해야 할 수 있음) — 패키지 시험 때 확인 | 쿡된 빌드에서 아레나 아트 · 하늘이 빠질 수 있음 | 우리 DefaultGame.ini (10/26 확인) |
| 아레나 콜리전 · 카메라 | 키 없음. 블록아웃 `Proxy_*` · 경계 6 m 투명 블로킹은 액터별 `Custom` 프로파일(카메라 채널 무시)이라 ini 변경 불필요 | 해당 없음 | 참고 | 경계 · 카메라 | CLAUDE.md 연석 · 경계 행 |
| [[채움: 10/26 새로 생긴 키]] | | | | | |

- **검 uasset 은 UE 재반입 뒤 갱신 필요:** 소켓 · 메시 값은 `SM_PlayerGreatsword` / `SM_KingSword` uasset 안에 들어 있고, YOONG 쪽 uasset 은 10/20 판이다. 박성철 v0.6 (`assets/export/props/v06_grip07/`) 과 왕의 검 v0.7 (`assets/export/props/v07_king15/`) FBX 를 UE 에 다시 반입(`unreal/import_swords_v02.py`)한 뒤에만 묶음을 만든다. 빌더는 uasset 이 FBX 보다 오래되면 멈춘다. 받는 쪽은 열어서 소켓 이름 5개 · 위치(`sockets_table.md`) · 배율 1 을 확인.
- **`MPC_Ending`:** `M_Sword_V02` 가 `/Game/YOONG/Cinematics/Animatic/MPC_Ending` 을 참조한다. 이 한 개만 묶음에 포함(애니매틱 시퀀스 등 나머지 `Cinematics/` 는 제외). 받는 쪽에서 같은 경로에 두어야 재질이 컴파일된다.
- **아레나 렌더 의존 설정:** 아레나는 Nanite 메시 · 소프트웨어 Lumen(`r.GenerateMeshDistanceFields=True` · `r.Lumen.TraceMeshSDFs=0` · 하드웨어 RT 끔) · Substrate · 무단위 노출 · LocalFogVolume 설정을 전제로 조명한다. 위 표 값이 다르면 같은 레벨이 더 어둡거나 안개가 안 보일 수 있다. 하늘 · 조명은 이번 묶음의 `L_Env_Sky`(하늘 구체 + 고정 SkyLight) 안에 들어 있어 이윤종이 따로 만들 것은 없다.
- **아레나 바닥 = 10/26 오후 판:** 아레나 바닥 = 10/26 오후 판: 바닥 메시 `SM_Arena_Floor_Irregular_v03ib3` + 재질 `M_Arena_Floor_v3f` / `MI_Arena_Floor_v3f`(정점색 R 비트 디코드), `L_Arena_Art` 에서 옛 `ArtFloor_v3d` 는 숨기고 `ArtFloor_v03ib3` 를 배치, TEMP 원판 2개 윗면 -3.5 cm, `Moss_Base` 0.71. 정면 보조광 `ARENA_FacadeFill_Rect`(85 cd · 7300 K, 조명 채널 1 — 영묘 정면과 석상 13개만 받음)가 켜져 있다. 바닥 전용 보조광 `ARENA_FloorFill_Cool_Rect`(채널 2)는 만들어 두었지만 **꺼진 상태**다(컷씬 검 킥커 조명과 채널이 겹치는지 확인 중). 바닥 재질 v3f 는 Nanite 변위를 쓰지 않으므로 표 첫 행의 `Nanite 변위` 키는 이번 묶음에 필요 없다(참고). 보조광 두 개는 조명 채널을 쓰므로(정면 보조광 = 채널 1, 바닥 보조광 = 채널 2) 받는 쪽에서 조명 채널을 건드리지 않는다. 영묘는 빌드 시점 판이다.
- 플러그인: 이번 묶음의 에셋이 요구하는 추가 플러그인은 `MANIFEST.json` 의 `plugins.required_by_assets` 에 자동 기록 (비어 있으면 엔진 기본 모듈만). 10/26 빌더 확인: 필요 플러그인 없음(엔진 기본 모듈만).
- `.uproject` 에 우리가 켠 플러그인(`MovieRenderPipeline`, `CascadeToNiagaraConverter`, `GameplayStateTree`, `ModelingToolsEditorMode`)은 **우리 에셋이 필요로 하는 것이 아니다** — 이윤종이 켤 필요 없음 (측정은 MANIFEST 로 재확인).
