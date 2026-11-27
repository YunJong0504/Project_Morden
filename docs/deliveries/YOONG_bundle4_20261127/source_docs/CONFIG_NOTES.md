# CONFIG_NOTES — 차이만 (묶음 4, 11/27)

원칙(회신 8절)은 묶음 3 과 같다: **필요한 설정 키의 차이만.** ini 전체 덮어쓰기와 PC 전용 설정 이전은 하지 않는다. 적용은 이윤종이 한다.

## 이번 묶음에서 바뀐 설정 키: 없음
이 묶음은 애니 9 에셋과 캐릭터 모델 2(임시)뿐이라 `DefaultEngine.ini` · `DefaultGame.ini` 키를 새로 요구하지 않는다. 묶음 3 의 `CONFIG_NOTES.md` 키 표(시작 맵 · 거리장 · Lumen · 노출 · `MapsToCook` 등)는 그대로 유효하고, 맵을 이번에 다시 보내지 않으므로 **이번 묶음으로 바뀌는 값은 0** 이다.

## 엔진 · 플러그인
- 엔진: **UE 5.7.4, 빌드 `5.7.4-51494982`**. 다른 버전이면 진행하지 않는다.
- 이 묶음의 에셋이 요구하는 추가 플러그인: `MANIFEST.json` 의 `plugins.required_by_assets` 에 자동 기록(드라이런 11/27: `AnimationData` · `ControlRig`, 둘 다 기본 켜짐 — 묶음 3 과 같다).

## 애니 · 모델 설정 메모
- **루트 모션 플래그**: 새 클립 9개 모두 에셋의 `enable_root_motion` 은 **꺼짐**(정식 `A_P12_Attack1` 등과 같은 설정). 그러나 **`A_Boss_Atk_Slam_v129` 는 클립 안에 루트 이동이 있다**(root 본 f59 +34 cm · 끝 +68 cm, UE y). 루트 모션을 쓰는 쪽(액터 이동으로 추출)으로 ABP 를 구성해야 한다 — `anim_table.md` 2절 · `README.md` 5절. `A_Boss_Parried_v38` 은 root 0 에서 시작한다.
- 샘플링은 60 Hz 고정으로 반입했다(걷기 `v14as` 계열만 원본이 30 Hz 격자 23키 → 45키@60 으로 보간). 노티파이 0 · 루프 없음 · 가산 없음.
- 스켈레톤: 박성철 전 클립 `ParkSC_Pilot_v04/SK_ParkSC_v04_ArmNull_Skeleton`(망토판 5개는 클립 트랙 89 = 몸 71 + 망토 18), 모르덴 전 클립 `Morden/SK_Morden_v05_wroot_Skeleton`(클립 트랙 71본).
- **모델(임시)**: 모르덴 `SK_Boss_Morden_B` 는 소켓 5(`grip_L` · `grip_R` · `guard` · `pommel` · `tip` @ `weapon_root`), 재질 슬롯 9, LOD 4. 박성철 `SK_Park_v14b` 는 메시 소켓 0(칼 = `weapon_root` 본 키), 슬롯 15, LOD 1. 둘 다 피직스 에셋 없음. 재질 부모 지정은 우리 프로젝트의 것이라, 같은 경로로 풀어야 깨지지 않는다.
- 이 메시들을 이윤종 BP 가 참조하는지는 이쪽에서 못 본다(`README.md` 5절).

## 메모
- **uasset 은 FBX 와 같은 판이다.** 빌더가 uasset 이 FBX 보다 오래되면 멈추는 게이트(`fbx_freshness`)를 통과했다. 받는 쪽에서도 `MANIFEST.json` 의 크기 · SHA256 으로 확인.
- 박성철 패링 v40 의 FBX 원본 파일 이름에는 `_미달` 꼬리가 붙어 있다(8.0 미달 임시판 표기) — UE 에셋 이름 `A_P15_Parry_v40` 에는 붙지 않았다.
