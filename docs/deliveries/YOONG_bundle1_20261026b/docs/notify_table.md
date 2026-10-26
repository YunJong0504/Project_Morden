# 노티파이 / 이벤트 표 (예정)

**가정: 아래 이름은 이윤종 C++ 에 없다.** 문서상 명칭일 뿐이며, 이윤종 쪽 기존 클래스 · 이벤트와 겹치면 이윤종 이름을 따른다. 이번 묶음(검 · 레벨)에는 노티파이를 가진 클립이 없다 — 다음 묶음 대비 초안이다.

| 이름 | 시각 (예정) | 의미 | 필요 클래스 (이윤종 쪽 가정) |
|---|---|---|---|
| `AN_Hit_Start` / `AN_Hit_End` (이름 미정) | 판정 구간 시작 / 끝 (평타 f14 ~ f18 @30, 시작값) | 검 궤적 구 트레이스 켜고 끄기 | 판정 노티파이 스테이트 (기존 임시 판정 구간이 있으면 그것) |
| `AN_Foot_L` / `AN_Foot_R` | 접지 프레임 (예: 달리기 시작 f4 / f9) | 발소리 · 발 고정 | 일반 이벤트 |
| `AN_Roll_InvStart` / `AN_Roll_InvEnd` (이름 미정) | 구르기 f0 / f24 | 전 구간 무적 | 상태 구간 (무적 로직은 이윤종) |
| `AN_Dash_FlashStart` | 돌진 예고 f30 | 예고 섬광 · 소리 (색만으로 구분하지 않음) | VFX · 사운드 트리거 |
| `AN_Dash_Grip` | 돌진 예고 f0 | 한손 -> 양손 전환 시작 | 왼손 IK 알파 커브 `Curve_IK_LeftHand` 와 연동 |
| `AN_Sword_Plant` / `AN_Grip_Release` / `AN_Grip_Handle` / `AN_KingSword_Pull` / `AN_Resonance_Cue` / `AN_End_Hold` | 엔딩 클립 f18 ~ f66 | 칼 꽂기 · 뽑기 · 공명음 | 컷씬 쪽 (남융) |
| `AN_Vine_Hit` · `AN_Vine_Cut` · `AN_Vine_LeafBurst_*` · `AN_Wind_Stop` · `AN_Vine_Land` · `AN_Vine_Rest` | 넝쿨 클립 | 소품 반응 · Niagara (남융) | 일반 이벤트 |
| `AN_Rock_Warn` / `AN_Rock_Impact` / `AN_Rock_Settle` | f0 / f45 / f75 | 낙석 예고 · 착지(피해 판정 프레임) · 정착 | 판정은 이윤종 |

커브: `Curve_IK_LeftHand` (0 = FK, 1 = 검에 붙음). 필요 클래스 · 이름 일치 여부는 이윤종 회신으로 [[채움]]. 정확한 시각은 클립 합격 뒤 `anim_table.md` 와 함께 확정.
