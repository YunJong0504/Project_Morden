from pathlib import Path
import csv,json,collections
stage=Path(r'C:/Users/user/Desktop/Unreal_Engine/03_Deliveries/YOONG_20261228_Integration')
review=Path(r'C:/Users/user/Desktop/Unreal_Engine/03_Deliveries/YOONG_20261228_Review')
out=stage/'Saved/organize'
with (review/'migration_plan_draft.csv').open(encoding='utf-8-sig',newline='') as f:
    rows=[r for r in csv.DictReader(f) if r['status']!='removed']
graph=json.loads((review/'dependencies.json').read_text(encoding='utf8'))
def package(path):
    return '/Game/'+path.removeprefix('Content/').rsplit('.',1)[0]
by_source={package(r['delivery_path']):r for r in rows}
assert len(by_source)==2284 and set(graph)==set(by_source),(len(graph),len(by_source))
root='/Game/ProjectMorden/'
locked={
'A_P11_Roll_225_ai3d_s43_v03_s103_v2_fin':'A_Player_Roll',
'A_P17_Thrust_s39_a10f_fin_s101_v2':'A_Player_Thrust',
'A_P19_HitFront_ai3d_rc02_ft_s49x_s112_v1':'A_Player_Hit',
'A_P21_Death_v66_s60':'A_Player_Death',
'A_Park_ParryRecoil_S155_tail11':'A_Player_Recoil'}
def fallback(src):
    rel=src.removeprefix('/Game/YOONG/')
    if rel.startswith('_Test/'):
        sub=rel.removeprefix('_Test/')
        if sub.startswith('S172_20261224/'):
            return root+'Animations/Source/'+sub.split('/')[-1]
        if sub.startswith(('Wave_','Retarget_')):
            return root+'Animations/Source/'+sub
        if sub.startswith(('Cloak_','Final_','Park_')):
            return root+'Characters/Source/'+sub
        if sub.startswith('VFX_'):
            return root+'VFX/Source/'+sub
        return root+'Environment/FinalDependencies/'+sub
    top,rest=rel.split('/',1)
    if top in ('Arena','Env','Kit'):
        return root+'Environment/'+{'Arena':'Arena','Env':'World','Kit':'Kit'}[top]+'/'+rest
    return root+rel
mapping={}
for src,r in by_source.items():
    name=src.rsplit('/',1)[-1]
    target=r['proposed_target'] or fallback(src)
    if name in locked:
        target=root+'Animations/Player/'+locked[name]
    mapping[src]=target
reverse=collections.defaultdict(list)
for src,dst in mapping.items():
    reverse[dst].append(src)
conflicts={dst:src for dst,src in reverse.items() if len(src)>1}
assert not conflicts,conflicts
def exists(pkg):
    return any((stage/'Content'/(pkg.removeprefix('/Game/')+ext)).is_file() for ext in ('.uasset','.umap'))
# All supplied new files, declared changes and existing changed assets are candidates.
# Previously removed files are restored only if referenced or explicitly revised by the sender.
selected={src for src,r in by_source.items() if r['status']=='new' or (r['status']=='changed' and (exists(mapping[src]) or r['sender_status']=='changed'))}
selected|={src for src in by_source if src.startswith('/Game/YOONG/Maps/') and not exists(mapping[src])}
# Guarantee dependencies of copied assets resolve to current or copied packages.
stack=list(selected)
while stack:
    for dep in graph.get(stack.pop(),[]):
        if dep in mapping and not exists(mapping[dep]) and dep not in selected:
            selected.add(dep)
            stack.append(dep)
# Local backdrop fix and the raw rig BPs are preserved; current versions already satisfy their references.
protected={'/Game/YOONG/Arena/Backdrop/BP_BackdropISM','/Game/YOONG/Characters/Boss/BP_Morden_M1a','/Game/YOONG/Characters/Player/BP_Player_M1a'}
selected-=protected
jobs=[]
for src in sorted(selected):
    row=by_source[src]
    path=review/row['delivery_path']
    target=out/'patched'/(mapping[src].removeprefix('/Game/')+path.suffix)
    jobs.append((path.as_posix(),target.as_posix()))
(out/'moves.txt').write_text(''.join(f'{s}|{d}\n' for s,d in sorted(mapping.items())),encoding='utf8')
(out/'jobs.txt').write_text(''.join(f'{s}|{d}\n' for s,d in jobs),encoding='utf8')
plan=[]
for src in sorted(by_source):
    row=by_source[src]
    plan.append(dict(source=src,target=mapping[src],status=row['status'],sender_status=row['sender_status'],
        existing=exists(mapping[src]),action='patch' if src in selected else ('reuse' if exists(mapping[src]) else 'skip_unused')))
with (out/'integration_plan.csv').open('w',encoding='utf-8-sig',newline='') as f:
    w=csv.DictWriter(f,fieldnames=list(plan[0]));w.writeheader();w.writerows(plan)
print('Packages to patch:',len(jobs),'existing/replaced:',sum(exists(mapping[s]) for s in selected),'new:',sum(not exists(mapping[s]) for s in selected))
print('Local assets skipped:',sum(r['action']=='skip_unused' for r in plan))
