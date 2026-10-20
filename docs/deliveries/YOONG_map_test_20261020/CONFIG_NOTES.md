# CONFIG_NOTES — 남융 YOONG 프로젝트 설정 (UE 5.7.4)

- 기준: `YOONG` 커밋 `924480bd` 의 `Config/DefaultEngine.ini`, `DefaultGame.ini`, `DefaultInput.ini` (사본은 `config_copies/` 에 **그대로** 들어 있다).
- 결정(10/20): 받는 쪽은 **남융의 프로젝트 설정을 그대로 따른다.** 적용은 이윤종이 한다. 남융은 이윤종 프로젝트를 건드리지 않는다.
- **ini 사본을 통째로 덮어쓰지 말 것.** 아래 표의 키만 골라 이윤종 쪽 `Config/DefaultEngine.ini` 의 같은 이름 섹션에 넣는다. 이 PC 전용 항목(7절)은 옮기지 않는다.
- 구분: **필수** = 다르면 같은 에셋이 눈에 띄게 다르게 나온다 / **권장** = 다르면 미세하게 달라진다 / **참고** = 이윤종 프로젝트 소유(대조만).
- 근거 표기: [측정] = 이 ini 파일의 실제 값, [일반 지식] = Epic 문서·일반적 동작, [시험 필요] = 두 프로젝트에서 같게 보이는지 아직 시험하지 못함.
- 이윤종 ini와의 diff는 **이윤종 ini 사본을 받은 뒤** 남융이 작성한다(지금은 미수령).

## 1. 렌더 — `DefaultEngine.ini` `[/Script/Engine.RendererSettings]` (룩에 직접 영향)

| 키 | 남융 값 [측정] | 구분 | 바꾸면 어떻게 달라지나 |
|---|---|---|---|
| `r.DynamicGlobalIlluminationMethod` | `1` (Lumen) | 필수 | 꺼지면 간접광이 사라져 전체가 훨씬 어둡고 평평해진다 |
| `r.ReflectionMethod` | `1` (Lumen 반사) | 필수 | 반사 방식이 달라져 금속·젖은 면 반사가 바뀐다 |
| `r.GenerateMeshDistanceFields` | `True` | 필수 | 소프트웨어 Lumen 과 거리장 그림자에 필요. 꺼지면 Lumen 이 제대로 동작하지 않는다 [일반 지식] |
| `r.Lumen.TraceMeshSDFs` | `0` | 필수 | Lumen 추적 방식(Global Tracing 쪽, 비용 낮음). 값이 다르면 가까운 간접광 정밀도가 달라진다 |
| `r.Lumen.HardwareRayTracing` | `False` | 필수 | 소프트웨어 Lumen 으로 고정. 켜면 룩과 비용이 달라진다 |
| `r.RayTracing` | `False` | 필수 | 하드웨어 레이트레이싱 전체 끔 |
| `r.RayTracing.RayTracingProxies.ProjectEnabled` | `True` | 참고 | 레이트레이싱을 끄고 있어 영향이 작다(브리프 제안 False 와 불일치, 기록만) |
| `r.Shadow.Virtual.Enable` | `1` | 필수 | 가상 섀도맵(VSM). 끄면 그림자 해상도·질감이 크게 달라진다 |
| `r.AllowStaticLighting` | `False` | 필수 | 정적 라이팅(라이트맵) 없음. 전부 동적이라 라이트맵 UV 를 쓰지 않는다 |
| `r.DefaultFeature.AutoExposure.ExtendDefaultLuminanceRange` | `True` (파일에 `True`/`true` 두 줄 중복) | 필수 | 노출 값(EV)의 해석 범위가 바뀐다. **다르면 같은 조명·노출 숫자가 다른 밝기로 읽힐 수 있다** [일반 지식, 시험 필요] |
| `r.DefaultFeature.LocalExposure.HighlightContrastScale` | `0.8` | 권장 | 로컬 노출 톤(밝은 쪽 대비) |
| `r.DefaultFeature.LocalExposure.ShadowContrastScale` | `0.8` | 권장 | 로컬 노출 톤(어두운 쪽 대비) |
| `r.Substrate` | `True` | 필수 | Substrate 재질 시스템 사용. **시작 시점 설정이라 바꾸면 에디터 재시작과 전체 셰이더 재컴파일이 필요**하다. 우리 마스터 재질(`M_Kit_Stone` 등)은 Substrate 노드를 직접 쓰지 않지만 켜짐/꺼짐에 따라 미세한 룩 차이가 날 수 있다 [시험 필요] |
| `r.Substrate.ProjectGBufferFormat` | `0` | 필수 | Substrate G-버퍼 형식(Substrate 켠 경우) |
| `r.SkinCache.CompileShaders` | `True` | 권장 | 스켈레탈 메시(캐릭터 단계)용. 이번 묶음의 맵에는 영향이 작다 |

## 2. 렌더 — `DefaultEngine.ini` `[SystemSettings]` (안개·Lumen 조정, 룩에 영향)

| 키 | 남융 값 [측정] | 구분 | 바꾸면 어떻게 달라지나 |
|---|---|---|---|
| `r.LocalFogVolume.GlobalStartDistance` | `50` | 필수 | 국지 안개 볼륨이 시작되는 거리(cm). 값이 다르면 가까운 곳의 안개 농도가 달라진다 |
| `r.LocalFogVolume.RenderIntoVolumetricFog` | `0` | 필수 | 국지 안개를 볼류메트릭 안개에 그리지 않음. 켜면 안개 모양·밝기가 달라진다 |
| `r.Lumen.CachedLightingPreExposure` | `-2` | 필수 | Lumen 캐시 조명의 사전 노출. 다르면 간접광 밝기가 달라질 수 있다 |
| `r.LumenScene.SurfaceCache.CardCaptureRefreshFraction` | `0` | 권장 | 정적 장면이라 카드 캡처를 새로 고치지 않음(GPU 비용 감소). 런타임에 재질 파라미터를 바꾸는 장면에서는 `0.125` 로 임시 복원해야 한다 |

## 3. 셰이더·하드웨어 — `[/Script/WindowsTargetPlatform.WindowsTargetSettings]`, `[/Script/HardwareTargeting.HardwareTargetingSettings]`

| 키 | 남융 값 [측정] | 구분 |
|---|---|---|
| `DefaultGraphicsRHI` | `DefaultGraphicsRHI_DX12` (두 줄 중복) | 권장 |
| `D3D12TargetedShaderFormats` | `PCD3D_SM5` 제거, `PCD3D_SM6` 추가 | 권장 |
| `D3D11TargetedShaderFormats` | `PCD3D_SM5` (제거 후 다시 추가) | 참고 |
| `TargetedHardwareClass` / `DefaultGraphicsPerformance` | `Desktop` / `Maximum` | 참고 |

## 4. 맵 설정·게임 모드 — `DefaultEngine.ini` `[/Script/EngineSettings.GameMapsSettings]`, `DefaultGame.ini` (이윤종 소유)

| 파일 | 키 | 남융 값 [측정] | 메모 |
|---|---|---|---|
| `DefaultEngine.ini` | `EditorStartupMap` | `/Game/YOONG/Maps/L_Main.L_Main` | 이윤종은 자기 시작 레벨을 유지하고, `L_Main` 은 시험용 상위 레벨로만 쓴다 |
| `DefaultEngine.ini` | `GameDefaultMap` | `/Game/YOONG/Maps/L_Main.L_Main` | 같음 |
| `DefaultEngine.ini` | `GlobalDefaultGameMode` | `/Game/ThirdPerson/Blueprints/BP_ThirdPersonGameMode.BP_ThirdPersonGameMode_C` | 서드퍼슨 템플릿 기본값. 이윤종 프로젝트에 없으면 무시 |
| `DefaultEngine.ini` | `bUseSplitscreen` 등 | `True`, `Horizontal`, `FavorTop` | 템플릿 기본값, 맵과 무관 |
| `DefaultGame.ini` | `MapsToCook` | `/Game/YOONG/Maps/L_Main`, `L_Tutorial_Blockout`, `L_Arena_Blockout` | 하위 레벨 `L_Arena_Art`, `L_Env_Sky` 는 `L_Main` 의 참조만으로 쿡됨(10/16 패키지 시험) |
| `DefaultGame.ini` | `ProjectName` | `Third Person BP Game Template` | 템플릿 이름 그대로, 맵과 무관 |

## 5. 입력 — `DefaultInput.ini` (이윤종 소유, 대조용)

| 키 | 남융 값 [측정] | 메모 |
|---|---|---|
| `DefaultPlayerInputClass` | `/Script/EnhancedInput.EnhancedPlayerInput` | Enhanced Input 사용 |
| `DefaultInputComponentClass` | `/Script/EnhancedInput.EnhancedInputComponent` | 같음 |
| `bEnableMouseSmoothing` | `True` | 템플릿 기본값. 접근성(마우스 가속 끔)과 따로 확인할 값 |
| 마우스 감도 `MouseX/MouseY/Mouse2D` | `0.07` | |
| 키 맵핑(액션/축) | **없음.** Enhanced Input 에셋은 이번 묶음에 들어 있지 않다 | 이 맵 에셋은 입력에 의존하지 않는다 |
| `ConsoleKeys` | `Tilde` | |

## 6. 콜리전 채널·프로파일

- 3개 ini 어디에도 `[/Script/Engine.CollisionProfile]` 섹션이 **없다** [측정]. 사용자 정의 오브젝트/트레이스 채널과 프로파일은 우리 프로젝트에 **없다**. 이윤종 프로젝트가 커스텀 채널(`ECC_GameTraceChannelN`)을 쓰고 있다면 순번이 어긋나는지만 확인해 달라.
- 블록아웃 액터는 내장 프로파일(`BlockAll`, `NoCollision`)에 컴포넌트 단위로 Camera 채널 응답을 `Ignore` 로 덮어쓴다. 이 설정은 ini 가 아니라 **레벨(.umap) 안**에 있어서 레벨과 함께 간다. 완성 에셋의 충돌은 메시 안의 `UCX_*` 에 있어 에셋과 함께 간다.
- 규약: 카메라는 벽·석상 충돌에 막히지 않음(Camera=Ignore), 프록시·마커·트리거는 NoCollision.

## 7. 옮기지 말 것 (남융 PC 전용)

| 섹션·키 | 이유 |
|---|---|
| `[/Script/AndroidFileServerEditor.AndroidFileServerRuntimeSettings]` 전체 (`SecurityToken` 포함) | 안드로이드 파일 서버 플러그인이 자동 생성한 값, 쓰지 않음. 사본에는 그대로 들어 있으나 이윤종 프로젝트로 옮기지 말 것 |
| `[/Script/PythonScriptPlugin.PythonScriptPluginSettings]` `bRemoteExecution=True` | 남융 PC 의 MCP 원격 실행용. 켜지 말 것 |
| `[DevOptions.Shaders]` `PercentageUnusedShaderCompilingThreads=70` | 남융 PC 의 RAM 불안정 대응용. 이윤종 PC 에서는 필요 없음 |
| `[/Script/Engine.Engine]` `ActiveGameNameRedirects` (`TP_ThirdPersonBP` → `YOONG`) | 남융 프로젝트 이름 이전 기록 |

## 8. 플러그인 (`.uproject`)

- 남융 `YOONG.uproject` 에 켜 둔 것: `ModelingToolsEditorMode`(에디터 전용), `GameplayStateTree`, `CascadeToNiagaraConverter`, `MovieRenderPipeline`.
- **이번 묶음의 맵 에셋은 이들 모두 필요 없다** [측정]. 추가로 켤 플러그인 없음.
- 마네킹 선택 묶음(`OPTIONAL_Epic_Mannequins`)을 쓰면 `ControlRig`, `AnimationData`(둘 다 엔진 기본 켜짐)가 필요하다. 자세한 목록은 `MANIFEST.json` 의 `required_plugins`.

## 9. 사용 방법 요약 (이윤종)

1. 1절 "필수" 키와 2절 "필수" 키를 이윤종 `DefaultEngine.ini` 에 맞춘다(다르게 두겠다면 이유를 알려 달라).
2. 에디터를 다시 시작하고 셰이더가 다 컴파일된 뒤 `L_Main` 의 같은 카메라로 스크린샷을 비교한다(노출 설정이 다르면 여기서 드러난다).
3. 달라 보이면 어느 키 때문인지 같이 줄여 가자(남융 연락).
