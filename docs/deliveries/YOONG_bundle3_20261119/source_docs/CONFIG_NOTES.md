# CONFIG_NOTES — 차이만 (묶음 3, 11/19)

원칙(회신 8절): **필요한 설정 키의 차이만.** ini 전체 덮어쓰기와 PC 전용 설정 이전은 하지 않는다. 적용은 이윤종이 하고, 적용 전에 사용자(이윤종) 확인을 받는다(`CODEX_적용_안내.md` 7단계).
이미 반영 확인된 것(회신 6.3절): `r.RayTracing=False`, `r.Lumen.HardwareRayTracing=False`, `r.LocalFogVolume.GlobalStartDistance=50`, `r.LocalFogVolume.RenderIntoVolumetricFog=0`, `r.Lumen.CachedLightingPreExposure=-2`, Substrate · Lumen · VSM · DX12/SM6 일치.
"이윤종 값" 칸은 **미대조** 상태다 — 10/24 회신 이후 ini 사본 대조 기록이 없다. 추정해서 적지 않는다.

## 엔진 · 플러그인
- 엔진: **UE 5.7.4, 빌드 `5.7.4-51494982`** (브랜치 `++UE5+Release-5.7`). 다른 버전이면 진행하지 않는다(낮은 엔진은 로드가 거부될 수 있음).
- 이 묶음의 에셋이 요구하는 추가 플러그인: `MANIFEST.json` 의 `plugins.required_by_assets` 에 자동 기록. 묶음 2 · 2a-1 은 `AnimationData` · `ControlRig`(둘 다 기본 켜짐)였다. 이번 드라이런(11/19) 결과: `AnimationData`(기본 켜짐) · `ControlRig`(기본 켜짐).
- YOONG `.uproject` 에 우리가 켠 플러그인(`ModelingToolsEditorMode` · `GameplayStateTree` · `CascadeToNiagaraConverter` · `MovieRenderPipeline`)은 **우리 에셋이 필요로 하는 것이 아니다** — 이윤종이 켤 필요 없음.

## 키 표 (우리 YOONG `Config/DefaultEngine.ini` · `DefaultGame.ini` 11/19 확인값)

| 키 (파일 · 섹션) | 우리 값 | 이윤종 값 | 구분 | 영향 |
|---|---|---|---|---|
| `GameDefaultMap` / `EditorStartupMap` (DefaultEngine `[/Script/EngineSettings.GameMapsSettings]`) | `/Game/YOONG/Maps/L_Main.L_Main` | 미대조 | 아레나 포함으로 **필수**(시작 맵이 `L_Main` 이어야 하위 5개가 한꺼번에 뜬다). 이윤종 시작 맵과 합치는 방법은 이윤종 선택(상위 레벨에 `Add Existing`, 오프셋 0) | 아레나가 안 보이거나 튜토리얼만 열림 |
| `r.GenerateMeshDistanceFields` | True | 미대조 | 필수 | 소프트웨어 Lumen · 거리장 |
| `r.Lumen.TraceMeshSDFs` | 0 | 미대조 | 권장 | Lumen 추적 방식(싼 쪽) |
| `r.DefaultFeature.AutoExposure.ExtendDefaultLuminanceRange` | True | 미대조 | 권장 | 노출 범위 해석 — 다르면 같은 조명이 다르게 읽힐 수 있음 |
| `r.DefaultFeature.LocalExposure.HighlightContrastScale` / `ShadowContrastScale` | 0.8 / 0.8 | 미대조 | 참고 | 톤 |
| 노출 방식 | 무단위: Manual · 보정 0 · Apply Physical Camera Exposure 끔 (PPV) | 미대조 | 필수(룩) | 같은 조명 값이 같은 밝기로 |
| `r.RayTracing` / `r.Lumen.HardwareRayTracing` | False / False | 반영 확인(회신 6.3) | 필수 | 소프트웨어 Lumen 전제 |
| `r.LumenScene.SurfaceCache.CardCaptureRefreshFraction` | 0 | 미반영(회신: 런타임 재질 변경 검증 필요) | 참고 | 반영 안 해도 됨 |
| `r.Nanite.Tessellation` | 1 (변위 재질을 쓸 때만; YOONG ini 에는 아직 없음) | 미대조 | **참고** — 이 묶음의 바닥 재질은 Nanite 변위를 쓰지 않는다 | 해당 없음 |
| `MapsToCook` (DefaultGame `[/Script/UnrealEd.ProjectPackagingSettings]`) | `L_Main` · `L_Tutorial_Blockout` · `L_Arena_Blockout` **3개뿐** | 미대조 | 패키징 때만. **`L_Arena_Art` · `L_Env_Sky` · `L_Arena_HfProps_20261117` · `L_Tutorial_Assembly_20261105` 는 목록에 없다**(소프트 참조 스트리밍 하위 레벨은 쿡 때 직접 지정해야 할 수 있음) — 패키지 시험 때 확인 | 쿡된 빌드에서 아레나 아트 · 하늘 · 소품이 빠질 수 있음 |
| 아레나 콜리전 · 카메라 | 키 없음 (블록아웃 `Proxy_*` · 경계 6 m 투명 블로킹은 액터별 `Custom` 프로파일) | 해당 없음 | 참고 | ini 변경 불필요 |

## 메모
- **검 uasset 은 FBX 와 같은 판이다.** 빌더가 uasset 이 FBX 보다 오래되면 멈추는 게이트(`fbx_freshness`)를 통과했다. 받는 쪽에서도 `MANIFEST.json` 의 크기 · SHA256 과 소켓 프로브(`ue_king_socket_probe_20261028.md`)로 확인.
- **`MPC_Ending`**: `M_Sword_V02` 가 `/Game/YOONG/Cinematics/Animatic/MPC_Ending` 을 참조한다. 이 한 개만 묶음에 포함(나머지 `Cinematics/` 는 제외). 같은 경로에 두어야 재질이 컴파일된다.
- **아레나 렌더 의존 설정:** 아레나는 Nanite 메시 · 소프트웨어 Lumen · Substrate · 무단위 노출 · LocalFogVolume 설정을 전제로 조명한다. 위 표 값이 다르면 같은 레벨이 더 어둡거나 안개가 안 보일 수 있다. 하늘 · 조명은 `L_Env_Sky`(하늘 구체 + 고정 SkyLight) 안에 있고, 국소 보조광은 `L_Arena_Art`(바닥 보조광 채널 2 · 95 cd, 정면 보조광 채널 1 · 96 cd)에 있다.
- **레벨 스트리밍:** `L_Main` 이 하위 5개를 소프트 참조로 항상 로드한다. 넝쿨 베기 시점 로드로 바꾸는 일은 이윤종 합의 항목.
- **World Partition:** 이윤종 상위 레벨이 World Partition 인지의 최종 답이 문서에 없다. `L_Main` 은 10/24 회신에서 "하위 4레벨 로드 · Map Check 오류 0 / 경고 0" 확인 기록만 있다(5레벨은 미확인).
- 애니는 별도 ini 키가 필요 없다. 루트 모션 · 노티파이 · 블렌드 설정은 이윤종 쪽 ABP 에서 정한다(`anim_table.md` · `notify_table.md`).
