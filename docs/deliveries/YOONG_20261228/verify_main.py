import unreal as u, pathlib, json, time, traceback
root=pathlib.Path(u.Paths.project_dir())
out=root/'Saved/Final20261228'
out.mkdir(parents=True,exist_ok=True)
level=u.get_editor_subsystem(u.LevelEditorSubsystem)
editor=u.get_editor_subsystem(u.UnrealEditorSubsystem)
g=u.GameplayStatics
report={'smoke':{},'sequences':[],'errors':[]}
seqs=[
('/Game/ProjectMorden/Cinematics/Entry_20261227/LS_Entry_v23',10.0667),
('/Game/ProjectMorden/Cinematics/Ending_20261227/LS_Ending_v22',29.1333),
('/Game/ProjectMorden/Cinematics/Epilogue_20261226/LS_Epilogue_v01',8.7)]
def save():
    (out/'main_smoke.json').write_text(json.dumps(report,indent=2),encoding='utf8')
def until(test,timeout=20):
    limit=time.monotonic()+timeout
    while not test():
        assert time.monotonic()<limit,'timeout'
        yield
def wait(seconds):
    limit=time.monotonic()+seconds
    while time.monotonic()<limit:yield
def begin():
    level.editor_request_begin_play()
    yield from until(lambda:editor.get_game_world() and g.get_player_character(editor.get_game_world(),0))
    yield from wait(.4)
def end():
    level.editor_request_end_play()
    yield from until(lambda:not editor.get_game_world())
    yield from wait(.25)
def pos(player):
    q=player.get_current_time()
    return (q.time.frame_number.value+q.time.sub_frame)*q.rate.denominator/q.rate.numerator
def run():
    try:
        yield from begin()
        w=editor.get_game_world()
        m=g.get_game_mode(w)
        p=g.get_player_character(w,0)
        b=g.get_actor_of_class(w,u.MordenBossCharacter)
        assert m.get_current_phase()==u.MordenGamePhase.START_SCREEN
        assert p.mesh.get_editor_property('skeletal_mesh_asset').get_name()=='SK_Player'
        assert b.mesh.get_editor_property('skeletal_mesh_asset').get_name()=='SK_Morden'
        sword,=[c for c in b.get_components_by_class(u.StaticMeshComponent) if 'Sword' in c.get_name()]
        yaw=sword.get_editor_property('relative_rotation').yaw
        assert abs((yaw+40+180)%360-180)<.01
        m.get_editor_property('StartScreenWidget').get_editor_property('StartButton').on_clicked.broadcast()
        yield from until(lambda:m.get_current_phase()==u.MordenGamePhase.TUTORIAL)
        yield from wait(.5)
        bar,=[v for v in u.ObjectIterator(u.UserWidget) if v.get_name().startswith('WBP_PlayerHealth_C_') and v.is_in_viewport()]
        clip,=[v for v in u.ObjectIterator(u.Widget) if v.get_name()=='FillClip' and bar.get_path_name() in v.get_path_name()]
        width=clip.get_editor_property('width_override') if isinstance(clip,u.SizeBox) else clip.get_editor_property('slot').get_size().x
        assert abs(width-264)<.1,width
        report['smoke']=dict(status='PASS',sword_yaw=yaw,health_width=width,player_health=p.get_editor_property('CurrentHealth'),boss_health=b.get_editor_property('CurrentHealth'))
        save()
        u.log('FINAL_MAIN_SMOKE '+str(report['smoke']))
        yield from end()
        for path,expected in seqs:
            yield from begin()
            w=editor.get_game_world()
            mode=g.get_game_mode(w)
            mode.get_editor_property('StartScreenWidget').get_editor_property('StartButton').on_clicked.broadcast()
            yield from until(lambda:mode.get_current_phase()==u.MordenGamePhase.TUTORIAL)
            yield from wait(.25)
            asset=u.load_asset(path)
            assert asset
            settings=u.MovieSceneSequencePlaybackSettings()
            settings.set_editor_property('pause_at_end',False)
            player,actor=u.LevelSequencePlayer.create_level_sequence_player(w,asset,settings)
            assert player and actor
            start=time.monotonic()
            player.play()
            peak=0.
            while player.is_playing():
                peak=max(peak,pos(player))
                assert time.monotonic()-start<expected+40
                yield
            assert peak>=expected-.25,(peak,expected)
            data=dict(sequence=path,expected_s=expected,max_playback_s=round(peak,4),status='PASS')
            report['sequences'].append(data)
            save()
            u.log('FINAL_MAIN_SEQUENCE '+str(data))
            yield from end()
    except Exception:
        report['errors'].append(traceback.format_exc())
        save()
        u.log_error('FINAL_MAIN_ERROR '+traceback.format_exc())
        level.editor_request_end_play()
        yield from wait(.5)
    u.unregister_slate_post_tick_callback(handle)
    u.SystemLibrary.quit_editor()
it=run()
def tick(dt):next(it,None)
handle=u.register_slate_post_tick_callback(tick)
