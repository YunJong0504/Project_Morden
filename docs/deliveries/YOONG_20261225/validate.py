import unreal as u, pathlib, csv, json
root=pathlib.Path(u.Paths.project_dir())
folder=root/'docs/deliveries/YOONG_20261225'
paths=['/Game/'+r['path'][8:].rsplit('.',1)[0] for r in csv.DictReader((folder/'inventory.csv').open(encoding='utf-8-sig'))]
out={'failed':[], 'loaded':0, 'maps':{},'bp':[]}
for path in paths:
    if path.startswith('/Game/YOONG/Maps/L_'): continue
    obj=u.load_asset(path)
    if not obj:out['failed'].append(path)
    else:
        out['loaded']+=1
        if isinstance(obj,u.Blueprint):
            out['bp'].append(path)
            u.BlueprintEditorLibrary.compile_blueprint(obj)
    if out['loaded']%250==0:u.log('YOONG_CHECK '+str(out['loaded']))
for path in [p for p in paths if p.startswith('/Game/YOONG/Maps/L_')]+['/Game/ProjectMorden/Maps/L_Morden_Main']:
    world=u.EditorLoadingAndSavingUtils.load_map(path)
    if not world:out['failed'].append(path)
    else:
        aa=u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
        out['maps'][path]=len(aa)
        if path.endswith('_torch'):
            (folder/(path.split('/')[-1]+'.txt')).write_text('\n'.join(a.get_actor_label()+' '+str(a.get_actor_location().to_tuple()) for a in aa if a.get_actor_label().startswith(('PlayerStart','Tut_Trigger','Blocking_3','BP_Tut','Proxy_'))),encoding='utf-8')
        del aa
    (folder/'validation.json').write_text(json.dumps(out,indent=2),encoding='utf-8')
u.log('YOONG_DONE '+str(out['loaded']))
