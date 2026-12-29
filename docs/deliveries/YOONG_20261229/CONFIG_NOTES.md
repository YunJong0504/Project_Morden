# CONFIG_NOTES — 받는 쪽에서 넣는 법

엔진: UE 5.7.4. C++ 코드 없음. 적용은 받는 쪽에서 합니다.

확인한 것: 이 묶음의 파일과 ini·uproject 만 둔 새 프로젝트에서 헤드리스(`-nullrhi`)로 모두 불러왔고 못 찾은 참조 0, 불러오기 오류 0, 블루프린트 14개 컴파일 오류 0, 맵 7개 배우 수 같음.
화면은 네 곳(튜토리얼 시작, 아레나 북쪽, 박성철, 모르덴)만 찍어 빠진 재질이 없는 것을 보았습니다.
확인 안 한 것: 나머지 화면, 플레이, 쿡·패키징.

## 켜야 하는 플러그인
| 플러그인 | 까닭 | 꺼져 있으면 |
|---|---|---|
| Chaos Cloth Asset Editor (`ChaosClothAssetEditor`) | 망토·앞자락 천, Dataflow | 망토와 앞자락이 없음 |
| Niagara | 효과, 애니 노티파이 | 효과 없음 |
| MetaSound | 음악·휘두름 소리 | 해당 소리 없음 |
| Control Rig | 애니 클립이 참조 | 확인 안 함 |
| Animation Compression Library (`ACLPlugin`) | 압축 설정 참조(엔진에 들어 있음) | 확인 안 함 |
| Interchange (`InterchangeAssets`) | 가져온 메시의 부모 재질 | 확인 안 함 |

## Substrate
`r.Substrate=True` 로 만든 재질입니다. 받는 프로젝트가 꺼져 있으면 재질이 다르게 보입니다. 켜면 셰이더를 다시 컴파일하므로 받는 프로젝트의 다른 재질도 눈으로 확인해 주십시오.

## 게임 모드
기본 게임 모드는 **묶음에 없습니다.** ini 사본의 `GlobalDefaultGameMode` 는 만든 쪽 프로젝트의 템플릿(`/Game/ThirdPerson/...`)을 가리키므로 옮기지 마십시오. 받는 쪽 게임 모드를 그대로 쓰고 기본 폰·보스로 `BP_Player_M1a`·`BP_Morden_M1a` 를 연결합니다.

## 시작 맵과 쿡 맵 목록
- 시작 맵: `/Game/YOONG/Maps/L_Main_20261216_torch`. 튜토리얼·경기장·하늘 하위 레벨 5개가 함께 열립니다.
- 쿡 목록(`DefaultGame.ini` 의 `[/Script/UnrealEd.ProjectPackagingSettings]`)에 넣을 줄:
  ```
  +MapsToCook=(FilePath="/Game/YOONG/Maps/L_Main_20261216_torch")
  +MapsToCook=(FilePath="/Game/YOONG/Maps/L_Tutorial_Assembly_20261216_torch")
  ```
  둘째 줄은 튜토리얼을 따로 열 때만 필요합니다.
- **ini 사본의 `MapsToCook` 세 줄(`L_Main`, `L_Tutorial_Blockout`, `L_Arena_Blockout`)은 옛 목록이니 옮기지 마십시오.**
- 소리·효과 가운데 코드로만 부르는 것은 쿡에서 빠질 수 있습니다. 블루프린트나 코드에 참조를 걸거나 `+DirectoriesToAlwaysCook=(Path="/Game/YOONG/Audio")`, `(Path="/Game/YOONG/VFX")` 를 더하십시오(쿡은 시험하지 않았습니다).

## 알아 둘 것
- 일부 에셋·재질 칸 이름에 `AI3D` 가 들어 있습니다. 에셋 안의 '가져온 파일' 기록은 비워 두었고 파일 이름은 `AI3D/…` 꼴입니다. 원본 파일에서 다시 가져오기(Reimport)는 되지 않으니 메시·텍스처를 고치셔야 하면 말씀해 주세요.
- 맵의 넝쿨 문 기본 클립은 옛 `A_Vine_Cut_v06` 입니다. 새 판은 코드에서 부릅니다(연결안내).
- `A_Boss_Dash_Run_S155_v6` 0초의 `SW_F3_DashStart_S256` 는 0.533초 반복 클립이라 바퀴마다 다시 납니다(파일 값으로 본 것, 귀로는 안 들음).

## 프로젝트 ini 에 적힌 값 (엔진 기본과 같은 값이 섞여 있는지는 대조 안 함)
| 파일·절 | 값 |
|---|---|
| DefaultEngine · RendererSettings | `r.Substrate=True`, `r.Substrate.ProjectGBufferFormat=0` |
| 〃 | `r.DynamicGlobalIlluminationMethod=1`, `r.ReflectionMethod=1` (Lumen), `r.Lumen.TraceMeshSDFs=0`, `r.Lumen.HardwareRayTracing=False` |
| 〃 | `r.Shadow.Virtual.Enable=1`, `r.AllowStaticLighting=False`, `r.GenerateMeshDistanceFields=True`, `r.SkinCache.CompileShaders=True` |
| 〃 | `r.RayTracing=False`, `r.RayTracing.RayTracingProxies.ProjectEnabled=True` |
| 〃 | `r.DefaultFeature.AutoExposure.ExtendDefaultLuminanceRange=True`, `r.DefaultFeature.LocalExposure.HighlightContrastScale=0.8`, `...ShadowContrastScale=0.8` |
| DefaultEngine · SystemSettings | `r.LocalFogVolume.GlobalStartDistance=50`, `r.LocalFogVolume.RenderIntoVolumetricFog=0`, `r.Lumen.CachedLightingPreExposure=-2`, `r.LumenScene.SurfaceCache.CardCaptureRefreshFraction=0` |
| DefaultEngine · Windows | DX12, SM6 |
| DefaultEngine · GameMapsSettings | 시작 맵 `L_Main_20261216_torch`. 기본 게임 모드 `/Game/ThirdPerson/Blueprints/BP_ThirdPersonGameMode` (묶음에 없음) |
| 콜리전 | 프로젝트 전용 채널·프로파일 절 없음(엔진 기본) |
| DefaultInput | `EnhancedPlayerInput` / `EnhancedInputComponent` |

## 넣는 순서(받는 프로젝트에서)
1. 받는 프로젝트를 먼저 따로 복사해 둡니다(되돌리기용).
2. 에디터를 끄고 `Content/YOONG/` 를 받는 프로젝트의 `Content/YOONG/` 로 넣습니다. 같은 이름이 있으면 덮기 전에 확인합니다.
3. 위 플러그인을 켭니다.
4. ini 사본(`ini_사본/`)은 통째로 덮지 말고 위 표의 줄만 옮깁니다.
5. 쿡 맵 목록을 더합니다(위).
6. 에디터를 켜고 셰이더 컴파일이 끝난 뒤 `Maps/L_Main_20261216_torch` 를 엽니다.
7. `먼저_읽기.md` 의 순서대로 읽어 주십시오.
