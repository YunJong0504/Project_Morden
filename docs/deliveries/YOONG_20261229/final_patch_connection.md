# 마지막 수정분 반영 (2026-12-31)

원본 YOONG_수정분_20261229. 두 맵의 크기·MD5가 전달 안내와 정확히 일치한다. 기존 YOONG_20261229_Review를 별도 FinalPatchReview에 복제해 수정 전·후 원본 메인 맵의 실제 액터를 대조했다. 두 경우 3,459개이며 변경된 액터는 아래 세 개다. 남쪽 안개문은 이번 변경 대상이 아니다.

| 본 프로젝트 맵 | 액터 | 변경 |
| --- | --- | --- |
| L_Morden_Main | TMP300I_Beam | Z 880 → 750cm |
| L_Morden_Main | TMP300I_Seat | Z 20 → -210.65cm, Z 스케일 1 → 1.1166667 |
| L_Tutorial | ART_Lintel | Z 880 → 750cm |

원본 경로와 본 프로젝트 경로가 다르므로 본 프로젝트에 두 맵을 직접 덮어쓰지 않고 검수본에서 확인한 세 액터의 변환을 적용했다. 본 프로젝트 액터 3,471개 중 위 세 개 외 위치, 회전, 크기 및 바운드 변경 0개, 추가·삭제 0개. Git 변경 맵은 L_Morden_Main과 L_Tutorial 두 개뿐이며 적용 전 원본은 Saved/FinalPatch_20261229/backup에 보관했다.

- 원본 전달 안내 및 수정 문서 3개는 기존 문서 폴더에 반영.
- 원본 매니페스트는 이전 전체 최종본 기준 보관. 이번 두 파일의 크기·MD5는 새 안내를 기준으로 확인.
- 영상 두 개는 참고용으로 전달되어 게임 에셋으로 추가하지 않았다.

## 실제 충돌 및 튜토리얼 검증

본 프로젝트 렌더링 포함 PIE. 서 있는 캡슐 180cm는 Y -4465.24에서 실제로 막히고 현재 안내는 앉기 유지. 앉은 캡슐 120cm로 Y -4800.55까지 이동해 통과, 다음 구르기 안내로 전환. 통과 후 C 해제 시 정상 일어서기. PASS.

- [원본 액터 변경](final_patch_source_map_changes.json)
- [본 프로젝트 적용 결과](final_patch_apply_result.json)
- [실제 충돌·앉기 안내 결과](final_patch_crouch_result.json)
- [적용 및 검증 스크립트](final_patch_apply_patch_maps.py), [집중 시험](final_patch_test_crouch_patch.py)

## 최신 패키징 및 통합 검증

- Development: Cook 2,748개, 오류 0·경고 0. 실제 1920×1080, 144FPS 제한 입력 경로 시작→튜토리얼→첫 패링→보스 300→0→엔딩·크레딧·후일담→종료 화면 258.51초 PASS. 플레이어 체력 90 유지. 일반 전투 평균 143.88FPS. [전체 경로 기록](final_patch_route.log).
- Shipping: 기존 개발 패키지 Cook으로 최종 Stage·Archive 성공. UBT가 한글 문서의 Git 경로 인용을 처리하지 못한 최초 실행은 해당 빌드 프로세스에만 core.quotepath=false를 적용해 복구했다.
- 로컬 실행 파일 Saved/packaging/FinalPatch_20261229/Shipping/Windows/Project_Morden.exe, 전체 Windows 폴더 42개 파일, 4,938,923,878바이트. Shipping 실행 본체 응답 확인 후 시험 프로세스만 종료. [실행 시작 기록](final_patch_shipping_startup.json).
- 이전 패키지는 보관. 이번 검증은 로컬에서 수행했다. 실제 Shipping 전체 수동 실행과 다른 PC 및 체감 검수는 이전과 같이 후속.
