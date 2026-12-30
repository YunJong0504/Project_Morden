import unreal as u,json,pathlib,traceback
out=pathlib.Path(u.Paths.project_saved_dir())/'FinalPatch_20261229'
def row(a):
    loc,rot,scale=a.get_actor_location(),a.get_actor_rotation(),a.get_actor_scale3d()
    center,extent=a.get_actor_bounds(False)
    return dict(label=a.get_actor_label(),class_name=a.get_class().get_name(),location=list(loc.to_tuple()),rotation=[rot.roll,rot.pitch,rot.yaw],scale=list(scale.to_tuple()),bounds_center=list(center.to_tuple()),bounds_extent=list(extent.to_tuple()))
def close(left,right):
    return len(left)==len(right) and all(abs(a-b)<.005 for a,b in zip(left,right))
try:
    assert u.get_editor_subsystem(u.LevelEditorSubsystem).load_level('/Game/ProjectMorden/Maps/L_Morden_Main')
    actors=u.get_editor_subsystem(u.EditorActorSubsystem)
    all_actors=actors.get_all_level_actors()
    changes=json.loads((out/'source_map_changes.json').read_text(encoding='utf-8-sig'))
    targets=[]
    for entry in changes:
        target,=[a for a in all_actors if a.get_actor_label()==entry['old']['label']]
        actual=row(target)
        for key in ('location','rotation','scale','bounds_center','bounds_extent'):
            assert close(actual[key],entry['old'][key]),(key,entry['old']['label'],actual,entry['old'])
        targets.append((target,entry['new']))
    before={a.get_path_name():row(a) for a in all_actors}
    for actor,new in targets:
        actor.modify()
        assert actor.set_actor_location(u.Vector(*new['location']),False,True)
        actor.set_actor_scale3d(u.Vector(*new['scale']))
        actual=row(actor)
        for key in ('location','rotation','scale','bounds_center','bounds_extent'):
            assert close(actual[key],new[key]),(key,actual,new)
        u.log('PATCH_APPLIED '+str((actor.get_actor_label(),actual)))
    after={a.get_path_name():row(a) for a in actors.get_all_level_actors()}
    affected=[k for k in before if before[k]!=after[k]]
    assert set(affected)=={a.get_path_name() for a,_ in targets} and before.keys()==after.keys(),affected
    assert u.EditorLoadingAndSavingUtils.save_dirty_packages(True,False)
    (out/'apply_result.json').write_text(json.dumps(dict(actor_count=len(after),changes=[dict(path=k,before=before[k],after=after[k]) for k in affected]),ensure_ascii=False,indent=2),encoding='utf8')
    u.log('PATCH_APPLY PASS '+str(len(affected)))
except Exception:
    u.log_error('PATCH_APPLY '+traceback.format_exc())
