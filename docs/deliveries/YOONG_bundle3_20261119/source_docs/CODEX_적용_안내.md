# Codex 적용 지시서 — 묶음 3 (bundle3_20261119) 을 이윤종의 Unreal 프로젝트에 적용한다

**목적과 네 일:** 남융이 보낸 UE 콘텐츠 묶음 zip(`/Game/YOONG/` 폴더 전체: 맵 7 · 확정 애니 · 캐릭터 기준 메시 · 검)을 이윤종(너의 사용자)의 UE 5.7.4 프로젝트에 **전체 교체 방식**으로 적용한다. 순서는 정해져 있다: 전제 확인 → zip 무결성 → 풀어서 파일별 해시 대조 → 문서를 읽고 영향 보고 → **시험 복사본에 먼저 적용·검증** → 통과하면 본 프로젝트에 적용·커밋 → ini 는 키만 반영. 각 단계에 통과 조건이 있고, **통과하지 못하면 멈추고 사용자에게 보고한다.** 이 묶음의 값(노티파이·루트·길이 등)은 제안이거나 남융의 실측값이지 이윤종의 게임플레이 결정이 아니다. 모르는 경로·값은 지어내지 말고 사용자에게 묻는다.

표기: `<프로젝트 루트>` = `.uproject` 가 있는 폴더 · `<엔진 루트>` = UE 5.7.4 설치 폴더 · `<zip 경로>` = 받은 content zip · `<풀기 폴더>` = 작업 폴더 밖에 새로 만들 폴더 · `<백업 폴더>` = 프로젝트 밖 폴더 · `<시험 복사본>` = 프로젝트 밖 새 폴더. 값은 사용자에게 받아 채운다. 명령은 Windows PowerShell 5.1 기준이다.

## 0. 금지 사항 (모든 단계에 적용)
- `/Game/YOONG` 안의 에셋을 직접 수정하지 않는다(저장·이름 변경·이동·삭제 포함). 고쳐야 하면 자기 폴더로 **복제**해서 하고, 원본 수정이 필요하면 남융에게 요청한다.
- `Content/YOONG` 에 **덮어쓰기 병합(Copy-Item -Force 로 위에 얹기, robocopy /MIR 로 합치기)을 하지 않는다.** 폴더째 교체만 한다.
- **Fix Up Redirectors 를 `YOONG` 폴더에 돌리지 않는다.**
- 엔진 버전이 5.7.4(CL 51494982)가 아니면 진행하지 않는다.
- zip SHA256 또는 MANIFEST 파일별 SHA256 이 하나라도 다른 상태로 진행하지 않는다.
- 노티파이·무적·패링 창·보스 프레임 같은 게임플레이 타이밍을 이 묶음의 문서 값으로 확정하지 않는다(제안값일 뿐, 결정은 이윤종).
- `.ini` 를 통째로 덮어쓰지 않는다. 사용자 확인 없이 설정을 바꾸지 않는다. 삭제는 사용자 확인 뒤에만(되도록 백업 폴더로 이동).
- 이 지시서에 없는 파일을 `<프로젝트 루트>` 밖에서 지우거나 옮기지 않는다.

## 1. 전제 확인
```powershell
$root = '<프로젝트 루트>'; $eng = '<엔진 루트>'
(Get-Content -Raw "$eng\Engine\Build\Build.version" | ConvertFrom-Json) | Select MajorVersion,MinorVersion,PatchVersion,Changelist,BranchName
Get-Process UnrealEditor,UnrealEditor-Cmd -ErrorAction SilentlyContinue | Select Name,Id
git -C $root status --porcelain; git -C $root log -1 --oneline
Get-PSDrive -Name ($root.Substring(0,1)) | Select Used,Free
```
통과 조건: MajorVersion 5 · MinorVersion 7 · PatchVersion 4 · **Changelist 51494982** / UnrealEditor 프로세스 없음(프로젝트가 닫혀 있음) / `git status --porcelain` 출력 없음(현재 작업이 모두 커밋됨 — 있으면 사용자에게 커밋 또는 보관을 요청하고 멈춘다) / 디스크 여유가 (풀린 묶음 약 1.3 GB + 기존 `Content\YOONG` 크기 + 시험 복사본 크기) 의 1.5 배 이상. **하나라도 아니면 멈추고 보고한다.** 프로젝트가 Git LFS 를 쓰면 `git lfs status` 도 확인한다.

## 2. zip 무결성
```powershell
(Get-FileHash -LiteralPath '<zip 경로>' -Algorithm SHA256).Hash
(Get-Item -LiteralPath '<zip 경로>').Length
```
기대 SHA256 과 기대 크기는 이 지시서와 함께 받은 `SHA256.txt`(content zip 과 같은 폴더)에 적혀 있다. 그 파일의 값과 위 출력이 **글자 그대로 같아야 한다**(대소문자만 무시). `SHA256.txt` 가 없으면 사용자에게 남융이 알려 준 값을 받는다. **다르면 열지 말고 멈춘다**(다시 복사 요청).

## 3. 풀기 + MANIFEST 전수 대조
`<풀기 폴더>` 는 **프로젝트와 작업 폴더 밖의 새 폴더**여야 하고 이미 있으면 멈춘다.
```powershell
$zip='<zip 경로>'; $dest='<풀기 폴더>'
if (Test-Path -LiteralPath $dest) { throw "풀기 폴더가 이미 있다" }
New-Item -ItemType Directory -Path $dest | Out-Null
tar -xf $zip -C $dest            # 한글 파일명 보존. tar 가 없으면 Expand-Archive 를 쓰되 누락이 나오면 멈춘다
$m = Get-Content -Raw -Encoding UTF8 "$dest\MANIFEST.json" | ConvertFrom-Json
$bad=@(); $n=0
foreach ($f in $m.files) {
  $n++; $p = Join-Path $dest ($f.path -replace '/','\')
  if (-not (Test-Path -LiteralPath $p)) { $bad += "누락 $($f.path)"; continue }
  if ((Get-Item -LiteralPath $p).Length -ne $f.size) { $bad += "크기 $($f.path)"; continue }
  if ((Get-FileHash -LiteralPath $p -Algorithm SHA256).Hash.ToLower() -ne $f.sha256.ToLower()) { $bad += "SHA $($f.path)" }
}
$all = (Get-ChildItem -LiteralPath $dest -Recurse -File).Count - 1   # MANIFEST.json 자신 제외
"MANIFEST 파일 $n 개 / 실제 $all 개 / 불일치 $($bad.Count)"; $bad | Select -First 30
$m.engine; $m.plugins.required_by_assets
```
통과 조건: 불일치 0 · MANIFEST 파일 수 = 실제 파일 수 · `$m.engine` 이 5.7.4 / CL 51494982 · 필요 플러그인이 모두 프로젝트에서 켜져 있거나 기본 켜짐(`$m.plugins` — 이전 묶음은 `AnimationData`·`ControlRig`). 아니면 멈추고 보고.
`$m.uncommitted_in_bundle` 이 비어 있지 않거나 `$m.base_commits` 가 dirty 로 표시돼 있으면 사용자에게 그대로 알린다.

## 4. 문서를 읽고 영향 보고 (적용 전에 사용자에게 먼저 요약)
`$dest\docs\` 의 `최종본_미완본_구분.md` · `README.md` · `CONFIG_NOTES.md` · `CHANGELOG.md` · `anim_table.md` 를 읽는다(필요하면 `notify_table.md` · `sockets_table.md` · `weapon_rig.md` · `licenses.md`). 그리고 **이 프로젝트의 참조**에 미치는 영향을 사용자에게 먼저 요약한다. 반드시 포함:
1. `CHANGELOG.md` 의 ⚠ 표: 같은 경로에서 **내용이 바뀐 에셋**(`/Game/YOONG/Characters/Park/Anims/A_P01_Idle` · `A_P15_Parry` · `A_P12_Attack1`), **바뀌지 않았지만 미확정인 에셋**(`A_P19_HitFront` — 옛 판 v04b), 맵 `L_Main` 의 하위 레벨 4 → 5개.
2. 이 프로젝트 안에서 위 네 에셋과 `L_Main` 을 참조하는 곳: `grep -r` 또는 에디터 Reference Viewer 로 ABP·Montage·BlendSpace·레벨·BP 를 찾아 목록으로 낸다(읽기만).
3. 이름 변경·삭제 목록(`CHANGELOG.md`)과 '이윤종 확인 필요' 로 남은 칸. 비어 있으면 "남융에게 확인 필요"라고 적는다.
4. 8.0 미만이라 이 묶음에 없는 클립(`anim_table.md` 아래 표): 이 프로젝트가 그 에셋 이름을 참조하고 있는지.
0. **`최종본_미완본_구분.md` 의 미완본 목록**(특히 모르덴 한손 평타 `A_Boss_Atk_Slam` — 같은 경로로 교체 예정, f45 이후 타이밍을 고정하지 말 것): 이 프로젝트가 미완본에 프레임 단위로 맞춰 둔 것(몽타주 구간·노티파이·판정 창·카메라)이 있는지 찾아 목록으로 낸다.
5. `licenses.md` 의 AI 3D 소품(`Kit/HfProps_20261117`, 레벨 `L_Arena_HfProps_20261117`): **상업 이용 약관 미확인 — 출시 전 확인 필요.**
6. **전체 교체로 사라지거나 바뀌는 파일**: 지금 `$root\Content\YOONG` 에 있는데 새 묶음 MANIFEST 에 없는 파일(= 교체하면 사라짐)과, 둘 다 있는데 해시가 다른 파일(= 내용이 바뀜)을 아래 스크립트로 뽑아 목록과 개수를 보여 준다. 사라질 파일 가운데 이 프로젝트가 참조하는 것이 있으면(2번 방식으로 찾는다) 반드시 따로 표시한다. 지금 `Content\YOONG` 안에 이 프로젝트에서 직접 고치거나 추가한 파일이 있었는지도 `git -C $root log --oneline -- Content/YOONG` 로 확인해 알린다(있으면 교체로 없어진다).
```powershell
$new = @{}; foreach ($f in $m.files) { if ($f.path -like 'Content/YOONG/*') { $new[$f.path.Substring(8).ToLower()] = $f.sha256.ToLower() } }
$gone=@(); $changed=@(); $base = "$root\Content\"
Get-ChildItem -LiteralPath "$root\Content\YOONG" -Recurse -File | ForEach-Object {
  $rel = $_.FullName.Substring($base.Length).Replace('\','/').ToLower()
  if (-not $new.ContainsKey($rel)) { $gone += $rel }
  elseif ((Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash.ToLower() -ne $new[$rel]) { $changed += $rel }
}
"사라질 파일 $($gone.Count) / 내용이 바뀔 파일 $($changed.Count)"; $gone | Select -First 50; $changed | Select -First 50
```
요약을 보여 주고 **사용자가 진행을 승인하면** 5단계로 간다. 승인이 없으면 멈춘다.

## 5. 별도 시험 복사본에 먼저 적용 (본 프로젝트는 아직 건드리지 않는다)
```powershell
$test='<시험 복사본>'; if (Test-Path -LiteralPath $test) { throw "시험 복사본 폴더가 이미 있다" }
robocopy $root $test /E /XD Intermediate Saved DerivedDataCache .vs .git /NFL /NDL /NJH /NJS   # 종료 코드 0~7 은 정상
$stamp = Get-Date -Format yyyyMMdd_HHmm; $bk = "<백업 폴더>\TestCopy_Content_YOONG_before_$stamp"
if (Test-Path -LiteralPath $bk) { throw "백업 폴더 이름이 이미 있다" }
if (Test-Path "$test\Content\YOONG") { Move-Item -LiteralPath "$test\Content\YOONG" -Destination $bk }   # 시험 복사본의 옛 YOONG 을 밖으로 이동(본 프로젝트 것이 아님)
robocopy "$dest\Content\YOONG" "$test\Content\YOONG" /E /NFL /NDL /NJH /NJS
```
`Content\YOONG` 가 아직 없으면 백업은 건너뛴다. 통과 조건: 복사 뒤 `$test\Content\YOONG` 의 파일 수·해시가 MANIFEST 의 `Content/YOONG/...` 항목과 정확히 같다(3단계 스크립트의 `$dest` 자리에 `$test` 를 넣고 `Content/` 로 시작하는 항목만 대조 — **MANIFEST 에 없는 파일이 있으면 병합된 것이므로 멈춘다**).

### 5-a. 에디터 확인 — 사람이 해야 하는 것 (사용자에게 요청하고 결과를 받는다)
`<시험 복사본>` 의 `.uproject` 를 UE 5.7.4 로 연다(처음엔 셰이더 컴파일이 오래 걸린다). 사용자에게 아래를 요청하고 각 결과(통과/실패 + 로그 줄·화면)를 받는다.
1. 열릴 때 로드 오류 0 (Output Log 에 `Error:` · `LoadErrors` · `Failed to load` 없음).
2. `Content/YOONG/Maps/L_Main` 을 연다 → Levels 창에 하위 레벨 5개(`L_Tutorial_Blockout` · `L_Arena_Blockout` · `L_Arena_Art` · `L_Env_Sky` · `L_Arena_HfProps_20261117`) 모두 로드. Map Check 오류 0.
3. `Content/YOONG` 에서 Reference Viewer 로 `L_Main`·`L_Tutorial_Assembly_20261105` 를 열어 **누락 참조 0** (`L_Tutorial_Assembly_20261105` 는 `L_Main` 에 연결돼 있지 않은 별도 레벨).
4. 좌표 3점 (UE cm): 전투 바닥 중심 **(0, 0, 0)** · 안개문 문설주 **(-3138, ±385, 600)** · 영묘 입구 `SM_Arena_Mausoleum_Portal` **(3000, 0, 90)**. 레벨 안 해당 액터의 Location 을 읽어 비교.
5. PIE 1회: `L_Main` 에서 시작 → 튜토리얼 PlayerStart 에서 스폰(자동), 크래시·로드 오류 없이 플레이 가능.
6. 검 메시 `SM_PlayerGreatsword`·`SM_KingSword` 를 열어 소켓 5개(`grip_R` `grip_L` `guard` `tip` `pommel`) 위치가 `sockets_table.md` 와 같음.
7. 애니: 에디터 Output Log 에서 `py "<경로>\check_anims.py"` 를 실행한다(아래 읽기 전용 스크립트를 네가 `<시험 복사본>\Saved\` 아래에 만들어 둔다). 출력의 각 정식 이름 에셋 **키 수 · Hz · 길이 · 루트 모션 플래그**가 `anim_table.md` 의 값과 같아야 한다.
```python
import unreal
paths = """<anim_table.md 의 정식 에셋 경로를 한 줄에 하나씩 — 확정 행과 A_P19_HitFront>""".split()
for p in paths:
    a = unreal.load_asset(p)
    if not a: print("NOASSET", p); continue
    dm = a.get_editor_property("data_model_interface"); fr = dm.get_frame_rate()
    print(p.split("/")[-1], int(dm.get_number_of_keys()), round(fr.numerator/fr.denominator,3), round(a.get_play_length(),3), a.get_editor_property("enable_root_motion"))
```
8. 에디터를 닫은 뒤 네가 `<시험 복사본>\Saved\Logs\*.log` 를 읽어 `Error:` · `LoadErrors` · `Missing` 줄을 모아 보고한다. **저장 안 한 변경이 없어야 한다**(저장하지 않고 닫는다 — `/Game/YOONG` 안 에셋을 저장하면 안 된다).
통과 조건: 1~8 전부 통과. **하나라도 실패하면 본 프로젝트는 건드리지 않고 멈춰서 9단계 형식으로 보고한다.**

## 6. 본 프로젝트에 적용 (5단계가 전부 통과했을 때만)
```powershell
git -C $root status --porcelain        # 비어 있어야 함
$bk2 = "<백업 폴더>\Project_Content_YOONG_before_$(Get-Date -Format yyyyMMdd_HHmm)"
if (Test-Path -LiteralPath $bk2) { throw "백업 폴더 이름이 이미 있다" }
Move-Item -LiteralPath "$root\Content\YOONG" -Destination $bk2      # 본 프로젝트의 옛 YOONG — 적용이 확인될 때까지 지우지 않는다
robocopy "$dest\Content\YOONG" "$root\Content\YOONG" /E /NFL /NDL /NJH /NJS
```
3단계의 해시 대조를 `$root` 에 다시 돌려 불일치 0 · 파일 수 일치를 확인한다. 그다음 에디터에서 5-a 의 1·2·5 를 본 프로젝트에서 한 번 더 요청한다. 통과하면 커밋한다: `git -C $root add -- Content/YOONG` 후 `git -C $root commit -m "묶음 3 (bundle3_20261119) 적용: /Game/YOONG 전체 교체"`. 이미 쓰던 에셋 참조(4단계 2번 목록)가 깨졌는지 확인하고, 깨졌으면 **사용자에게 보고**한다(임의로 고치지 않는다).

## 7. ini 는 키만 반영 (사용자 확인 뒤)
`CONFIG_NOTES.md` 의 키 표와 이 프로젝트의 `Config/DefaultEngine.ini`·`DefaultGame.ini` 를 비교해 **다른 키와 값만** 목록으로 만들어 사용자에게 보여 준다. 사용자가 항목별로 승인한 것만 해당 줄만 고친다(통째 덮어쓰기 금지). `MapsToCook` 에 레벨을 더하는 일은 패키징 때만 필요하다. 반영한 키와 이전 값을 보고서에 적는다.

## 8. 되돌리는 방법
- 커밋 전: 본 프로젝트의 `Content\YOONG` 를 지우지 말고 새 이름으로 옆으로 옮긴 뒤(`Move-Item`), `<백업 폴더>\Content_YOONG_before_*` 를 `Content\YOONG` 로 되돌린다.
- 커밋 후: `git -C $root revert <커밋 해시>` 로 되돌리거나(공유 브랜치 규칙을 따른다) 백업 폴더를 되돌린 뒤 새 커밋을 만든다. 삭제·`reset --hard` 는 사용자 승인 뒤에만.
- 백업 폴더는 적용이 완전히 확인될 때까지 지우지 않는다.

## 9. 알려진 문제와 이 묶음에 없는 것 → 돌려보낼 때의 형식
알려진 문제: `README.md` 4절. 요약 — 게임 BP 는 마네킹만 참조하고 박성철·모르덴 기준 메시는 어떤 BP·레벨도 참조하지 않는다 / 노티파이는 에셋에 없다 / 모르덴 걷기 시작·멈춤은 클립 안 루트 0(`docs/root_plan_*.json` 이 정본) / 모르덴 회전 3종은 루트 모션 ON / 망토 클립은 `_Cape` / 피직스 에셋 없음 / 소품 재배치는 게임 노출의 먼 구도에서 거의 안 보임 / `A_P19_HitFront` 는 미확정 옛 판.
이 묶음에 없는 것: 8.0 미만·미제작 애니(같은 문서 아래 표), 옷·갑옷 입힌 캐릭터 메시, VFX·음향·UI, 시험 레벨.
**문제를 발견하면 남융에게 이 형식으로 돌려보낸다(사용자가 전달):**
```
에셋 경로: /Game/YOONG/...            (정확히)
단계: 5-a 의 몇 번 / 어디서 발견
증상: 한 줄 (예상 vs 실제)
로그: Output Log 의 해당 줄 그대로 (Error/Warning 줄과 앞뒤 2줄)
스크린샷: 파일 경로 (에디터 창만, 화면 전체 X)
재현: 시험 복사본에서 같은 증상 / 본 프로젝트에서만
MANIFEST 해시 일치 여부: 일치 / 불일치(파일명)
```

## 10. 사용자(이윤종)에게 보고할 형식 (끝나면 이 형식으로 한국어 보고)
```
결론: 적용 완료 / 시험 복사본에서 중단 / 본 프로젝트 적용 후 문제 있음 (한 줄)
1. 전제: 엔진 5.7.4 CL 51494982 일치 · 커밋 상태 · 디스크
2. zip SHA256: 일치/불일치   3. MANIFEST 대조: 파일 n개 · 불일치 n
4. 영향 요약: 바뀐 에셋 3건 + 이 프로젝트의 참조처 목록
5. 시험 복사본 검증: 5-a 의 1~8 각각 통과/실패 + 근거
6. 본 프로젝트: 적용 여부 · 커밋 해시 · 백업 폴더 위치
7. ini: 반영한 키 / 보류한 키
8. 남은 일과 사용자가 직접 해야 할 일(에디터 확인 등)
9. 되돌리는 방법(백업 경로 포함)
```
