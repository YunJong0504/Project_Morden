import unreal as u, pathlib, json, time, traceback
folder=pathlib.Path(u.Paths.project_dir())/'docs/deliveries/YOONG_20261225'
editor=u.get_editor_subsystem(u.UnrealEditorSubsystem)
level=u.get_editor_subsystem(u.LevelEditorSubsystem)
start=time.monotonic()
stage=0
report={}
def tick(dt):
    global stage, start
    if stage==2:
        if time.monotonic()-start>2:
            u.unregister_slate_post_tick_callback(handle)
            u.SystemLibrary.quit_editor()
        return
    try:
        if stage==0 and time.monotonic()-start>2:
            level.editor_request_begin_play()
            start=time.monotonic()
            stage=1
        elif stage==1 and time.monotonic()-start>2:
            w=editor.get_game_world()
            g=u.GameplayStatics
            gm=g.get_game_mode(w)
            p=g.get_player_character(w,0)
            bosses=g.get_all_actors_of_class(w,u.MordenBossCharacter)
            report.update(map=w.get_name(),phase=str(gm.get_current_phase()),player=p.get_actor_location().to_tuple(),boss_count=len(bosses),hud=gm.get_editor_property('GameHUDWidget').is_in_viewport(),speed=g.get_global_time_dilation(w))
            assert len(bosses)==1
            boss=bosses[0]
            report.update(boss=boss.get_actor_location().to_tuple(),player_hp=p.get_editor_property('CurrentHealth'),boss_hp=boss.get_editor_property('CurrentHealth'))
            assert gm.get_current_phase()==u.MordenGamePhase.FIRST_PARRY and report['hud'] and abs(report['speed']-0.4)<0.01
            assert abs(report['player'][0]-1550)<50 and abs(report['player'][2]-96)<30
            assert report['player_hp']==90 and report['boss_hp']==300 and report['boss'][2]>90
            report['ok']=True
        else:return
    except Exception:
        report['error']=traceback.format_exc()
    else:
        if not report:return
    (folder/'play_check.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
    level.editor_request_end_play()
    stage=2
    start=time.monotonic()
handle=u.register_slate_post_tick_callback(tick)
