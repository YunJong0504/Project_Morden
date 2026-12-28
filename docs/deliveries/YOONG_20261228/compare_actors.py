import json,collections,pathlib
s=pathlib.Path(r'C:/Users/user/Desktop/Unreal_Engine/03_Deliveries/YOONG_20261228_Integration/Saved/organize')
r=pathlib.Path(r'C:/Users/user/Desktop/Unreal_Engine/03_Deliveries/YOONG_20261228_Review')
old=json.loads((s/'baseline.json').read_text())['actors']
new=json.loads((r/'final_persistent_actors.json').read_text())
a={x['label']:x for x in old if 'L_Morden_Main' in x['outer']}
b={x['label']:x for x in new}
changed=[]
for k,x in a.items():
    if k not in b:continue
    y=b[k]
    if any(any(abs(a-b)>0.01 for a,b in zip(x[prop],y[prop])) for prop in ('loc','rot','scale')):
        changed.append((k,x['loc'],y['loc']))
print('old',len(a),'new',len(b),'old-only',sorted(set(a)-set(b)),'new-only',len(set(b)-set(a)),'transforms changed',len(changed))
print(changed[:25])
