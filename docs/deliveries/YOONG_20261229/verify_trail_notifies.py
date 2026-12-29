import unreal as u, json, pathlib, traceback
out=pathlib.Path(u.Paths.project_dir())/'Saved'/'TrailValidation'
out.mkdir(parents=True,exist_ok=True)
res={}
try:
    lib=u.AnimationLibrary
    for rel,start,duration,system,hit in (
        ('Player/A_Player_Attack',.383,.257,'NS_SwordTrail_Attack1',[.47,.52]),
        ('Boss/A_Boss_Attack',.867,.307,'NS_SwordTrail_Slam',[.94,1.04]),
        ('Boss/A_Boss_Strike',.367,.290,'NS_SwordTrail_Dash',[.37,.55])):
        a=u.load_asset('/Game/ProjectMorden/Animations/'+rel)
        matches=[]
        rows=[]
        for n in lib.get_animation_notify_events(a):
            t=lib.get_anim_notify_event_trigger_time(n)
            d=lib.get_anim_notify_event_duration(n)
            row={'name':str(n.get_editor_property('notify_name')),'start':t,'duration':d}
            state=n.get_editor_property('notify_state_class')
            if state:
                row['class']=state.get_class().get_name()
                try:
                    asset=state.get_editor_property('template')
                    if asset: row['asset']=asset.get_path_name()
                except Exception: pass
            rows.append(row)
            if system in row.get('asset',''):matches.append(row)
        res[rel]={'events':rows,'hit_window':hit}
        assert len(matches)==1,(rel,rows)
        row=matches[0]
        assert abs(row['start']-start)<.02 and abs(row['duration']-duration)<.02,(rel,row)
        assert row['start']<=hit[0]+.005 and row['start']+row['duration']>=hit[1],(rel,row,hit)
    res['pass']=True
except Exception:
    res['error']=traceback.format_exc()
    u.log_error(res['error'])
(out/'notify_validation.json').write_text(json.dumps(res,indent=2),encoding='utf8')
u.log('TRAIL_VALIDATION '+str(res.get('pass',False)))
