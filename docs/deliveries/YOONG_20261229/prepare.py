from pathlib import Path
import csv,json
main=Path(r'C:/Users/user/Desktop/Unreal_Engine/01_Projects/Project_Morden')
stage=Path(r'C:/Users/user/Desktop/Unreal_Engine/03_Deliveries/YOONG_20261229_Integration')
review=Path(r'C:/Users/user/Desktop/Unreal_Engine/03_Deliveries/YOONG_20261229_Review')
out=stage/'Saved/organize'
def read(p):
 with p.open(encoding='utf-8-sig',newline='') as f:return list(csv.DictReader(f))
def pkg(path):return '/Game/'+path.removeprefix('Content/').rsplit('.',1)[0]
rows={pkg(r['path']):r for r in read(review/'comparison.csv') if r['status']!='removed'}
mapping={r['source']:r['target'] for r in read(main/'docs/deliveries/YOONG_20261228/integration_plan.csv')}
for source in rows:
 if source in mapping:continue
 rel=source.removeprefix('/Game/YOONG/')
 if rel.startswith('VFX/Combat/SwordTrail_20261229/'):
    mapping[source]='/Game/ProjectMorden/'+rel
 elif rel.startswith('_Test/VFX_S269/'):
    mapping[source]='/Game/ProjectMorden/VFX/Combat/SwordTrail_20261229/Geometry/'+rel.split('/')[-1]
 else:raise RuntimeError('Unexpected source: '+source)
assert set(mapping)==set(rows) and len(set(mapping.values()))==len(mapping),(len(mapping),len(rows))
def exists(p):
 return any((stage/'Content'/(p.removeprefix('/Game/')+ext)).is_file() for ext in ('.uasset','.umap'))
graph=json.loads((review/'dependencies.json').read_text())
selected={p for p,r in rows.items() if r['status'] in ('new','changed')}
stack=list(selected)
while stack:
 for dep in graph.get(stack.pop(),[]):
    if dep in mapping and not exists(mapping[dep]) and dep not in selected:
        selected.add(dep);stack.append(dep)
assert len(selected)==22,selected
plan=[]
jobs=[]
for src in sorted(selected):
 r=rows[src];target=mapping[src]
 path=review/r['path']
 dst=out/'patched'/(target.removeprefix('/Game/')+path.suffix)
 jobs.append((path.as_posix(),dst.as_posix()))
 plan.append(dict(source=src,target=target,status=r['status'],action='patch',exists=exists(target)))
(out/'moves.txt').write_text(''.join(f'{s}|{d}\n' for s,d in sorted(mapping.items())),encoding='utf8')
(out/'jobs.txt').write_text(''.join(f'{s}|{d}\n' for s,d in jobs),encoding='utf8')
with (out/'integration_plan.csv').open('w',encoding='utf-8-sig',newline='') as f:
 w=csv.DictWriter(f,fieldnames=list(plan[0]));w.writeheader();w.writerows(plan)
print('Patch:',len(plan),'new:',sum(not r['exists'] for r in plan),'updated:',sum(r['exists'] for r in plan))
for r in plan:print(r['status'],r['target'])
