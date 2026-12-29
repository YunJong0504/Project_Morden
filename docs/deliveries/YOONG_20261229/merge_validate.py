import unreal as u, pathlib, json,csv,traceback
root=pathlib.Path(u.Paths.project_dir())
out=root/'Saved/organize'
previous=json.loads((out/'baseline.json').read_text())
intro=json.loads((out/'intro_s0_map.json').read_text())
with (out/'integration_plan.csv').open(encoding='utf-8-sig',newline='') as f:
    plan=list(csv.DictReader(f))
patches={r['target'] for r in plan if r['action']=='patch'}
result={'map':{},'animations_restored':[],'loaded':0,'failed':[],'blueprints':[],'missing':[],'errors':[]}
def save():
    (out/'integration_validation.json').write_text(json.dumps(result,indent=2),encoding='utf8')
lib=u.EditorAssetLibrary
try:
    registry=u.AssetRegistryHelpers.get_asset_registry()
    registry.scan_paths_synchronous(['/Game/ProjectMorden'],force_rescan=True)
    for path,props in previous['animations'].items():
        if path not in patches:continue
        obj=u.load_asset(path)
        assert isinstance(obj,u.AnimSequence),path
        for prop in ('force_root_lock','enable_root_motion'):
            obj.set_editor_property(prop,props[prop]=='True')
        enum=props['root_motion_root_lock'].split('.')[1].split(':')[0]
        obj.set_editor_property('root_motion_root_lock',getattr(u.RootMotionRootLock,enum))
        obj.set_editor_property('rate_scale',float(props['rate_scale']))
        assert lib.save_loaded_asset(obj,False),path
        result['animations_restored'].append(path)

    path='/Game/ProjectMorden/Maps/L_Morden_Main'
    layer='/Game/ProjectMorden/Maps/L_Morden_Gameplay'
    world=u.EditorLoadingAndSavingUtils.load_map(path)
    assert world
    levels=[x.get_outer().get_path_name() for x in u.EditorLevelUtils.get_levels(world)]
    if not any('L_Morden_Gameplay' in x for x in levels):
        assert u.EditorLevelUtils.add_level_to_world(world,layer,u.LevelStreamingAlwaysLoaded)
    assert u.EditorLoadingAndSavingUtils.save_map(world,path)
    world=u.EditorLoadingAndSavingUtils.load_map(path)
    assert world
    actors=u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
    by_name={a.get_actor_label():a for a in actors}
    actual=[]
    for row in previous['actors']:
        if 'L_Morden_Gameplay' not in row['outer']:continue
        a=by_name[row['label']]
        assert a.get_class().get_name()==row['cls'],row['label']
        for key,val in [('loc',a.get_actor_location().to_tuple()),('rot',a.get_actor_rotation().to_tuple()),('scale',a.get_actor_scale3d().to_tuple())]:
            assert max(abs(x-y) for x,y in zip(val,intro['after'][row['label']][('loc','rot','scale').index(key)]))<.01,(row['label'],key,val,intro['after'][row['label']])
        actual.append(row['label'])
    boss=by_name['MordenBoss']
    swords=[c for c in boss.get_components_by_class(u.StaticMeshComponent) if 'Sword' in c.get_name()]
    assert len(swords)==1
    sword=swords[0]
    rotation=sword.get_editor_property('relative_rotation')
    assert abs((rotation.yaw+40+180)%360-180)<.01,rotation
    result['map']={'actors':len(actors),'gameplay_actors_preserved':actual,'levels':[x.get_outer().get_path_name() for x in u.EditorLevelUtils.get_levels(world)],'boss_sword_yaw':rotation.yaw}
    save()

    registry.scan_paths_synchronous(['/Game/ProjectMorden'],force_rescan=True)
    opts=u.AssetRegistryDependencyOptions(include_soft_package_references=True,include_hard_package_references=True)
    assets=registry.get_assets_by_path('/Game/ProjectMorden',recursive=True)
    packages={str(a.package_name) for a in assets}
    for a in assets:
        path=str(a.package_name)
        for dep in registry.get_dependencies(path,opts) or []:
            dep=str(dep)
            if dep.startswith('/Game/') and dep not in packages:
                result['missing'].append([path,dep])
    result['trail_dependencies']={}
    for name in ('Boss/A_Boss_Strike','Boss/A_Boss_Attack','Player/A_Player_Attack'):
        path='/Game/ProjectMorden/Animations/'+name
        deps=[str(d) for d in registry.get_dependencies(path,opts) or [] if 'SwordTrail_20261229' in str(d)]
        assert any('NS_SwordTrail' in d for d in deps),(path,deps)
        result['trail_dependencies'][path]=deps
    for path in sorted(packages):
        if path.startswith('/Game/ProjectMorden/Maps/'):continue
        obj=u.load_asset(path)
        if not obj:
            result['failed'].append(path)
            continue
        result['loaded']+=1
        if isinstance(obj,u.Blueprint):
            u.BlueprintEditorLibrary.compile_blueprint(obj)
            if not u.BlueprintEditorLibrary.generated_class(obj):
                result['failed'].append(path+' class missing')
            result['blueprints'].append(path)
        if result['loaded']%300==0:
            u.log('INTEGRATION_PROGRESS '+str(result['loaded']))
    save()
    assert not result['failed'] and not result['missing'],(len(result['failed']),len(result['missing']))
    u.log('INTEGRATION PASS '+str(len(packages))+' '+str(len(result['blueprints'])))
except Exception:
    result['errors'].append(traceback.format_exc())
    save()
    u.log_error('INTEGRATION FAIL '+traceback.format_exc())
