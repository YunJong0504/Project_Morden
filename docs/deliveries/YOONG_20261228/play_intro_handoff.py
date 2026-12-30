"""Focused first-entry, first-parry retry, playback failure and interruption tests."""
import unreal as u, time, pathlib, json, traceback, math
out=pathlib.Path(u.Paths.project_saved_dir())/'IntroConnection'
ed=u.get_editor_subsystem(u.UnrealEditorSubsystem)
le=u.get_editor_subsystem(u.LevelEditorSubsystem)
g=u.GameplayStatics
P=u.MordenGamePhase
V=u.Vector
report=[]
def wait(s):
    limit=time.monotonic()+s
    while time.monotonic()<limit:yield
def until(p,timeout=15):
    limit=time.monotonic()+timeout
    while not p():
        assert time.monotonic()<limit,'timeout'
        yield
def current():
    w=ed.get_game_world()
    return w,g.get_game_mode(w),g.get_player_character(w,0),g.get_actor_of_class(w,u.MordenBossCharacter),g.get_player_controller(w,0)
def press(key):
    sub,=[a for a in u.ObjectIterator(u.EnhancedInputLocalPlayerSubsystem) if a.get_outer().get_name().startswith('LocalPlayer_')]
    sub.inject_input_vector_for_action(u.load_asset('/Game/ProjectMorden/Input/Actions/IA_'+key),V(1,0,0),[],[])
def save():
    (out/'intro_tests.json').write_text(json.dumps(report,indent=2),encoding='utf8')
def start_fixture(fallback=False):
    le.editor_request_begin_play()
    yield from until(lambda:ed.get_game_world() and g.get_player_character(ed.get_game_world(),0))
    yield from wait(.3)
    w,m,p,b,pc=current()
    u.SystemLibrary.execute_console_command(w,'t.MaxFPS 120')
    m.get_editor_property('StartScreenWidget').get_editor_property('StartButton').on_clicked.broadcast()
    yield from until(lambda:m.get_current_phase()==P.TUTORIAL)
    m.set_editor_property('CurrentLesson',u.MordenLesson.GATE)
    if fallback:
        assert u.load_asset('/Game/ProjectMorden/Cinematics/Entry_20261227/LS_Entry_v23')
        m.set_editor_property('BossIntroSequence',None)
        assert not m.get_editor_property('BossIntroSequence')
    p.set_actor_location_and_rotation(V(-3080,0,100),u.Rotator(),False,True)
    p.character_movement.stop_movement_immediately()
    yield from until(lambda:m.get_current_phase()!=P.TUTORIAL,3)
    return w,m,p,b,pc
def end():
    le.editor_request_end_play()
    yield from until(lambda:not ed.get_game_world(),10)
    yield from wait(.25)
def status(w,m,p,b,pc):
    anim=b.mesh.get_anim_instance()
    montage=anim.get_current_active_montage()
    return dict(phase=str(m.get_current_phase()),player_location=list(p.get_actor_location().to_tuple()),
      boss_location=list(b.get_actor_location().to_tuple()),rate=g.get_global_time_dilation(w),fps=u.SystemLibrary.get_console_variable_float_value('t.MaxFPS'),
      player_hidden=p.get_editor_property('hidden'),boss_hidden=b.get_editor_property('hidden'),player_collision=p.get_actor_enable_collision(),boss_collision=b.get_actor_enable_collision(),
      player_hp=p.get_editor_property('CurrentHealth'),boss_hp=b.get_editor_property('CurrentHealth'),
      montage_pos=anim.montage_get_position(montage) if montage else -1,
      view=pc.get_view_target().get_name(),camera=list(pc.player_camera_manager.get_camera_location().to_tuple()),
      ignore_move=pc.is_move_input_ignored(),ignore_look=pc.is_look_input_ignored(),
      sequence_active=bool(next((a for a in g.get_all_actors_of_class(w,u.LevelSequenceActor) if a.get_sequence() and a.get_sequence().get_name()=='LS_Entry_v23'),None)))
def verify_first(w,m,p,b,pc):
    s=status(w,m,p,b,pc)
    assert m.get_current_phase()==P.FIRST_PARRY,s
    assert abs(s['rate']-.4)<.01 and s['fps']==120,s
    assert not s['player_hidden'] and not s['boss_hidden'] and s['player_collision'] and s['boss_collision'],s
    assert not s['ignore_move'] and not s['ignore_look'] and not s['sequence_active'],s
    assert s['player_hp']==90 and s['boss_hp']==300,s
    assert .29<=s['montage_pos']<.47,s
    assert abs(p.get_actor_location().x-904.74)<10 and abs(b.get_actor_location().x-1107.30)<10,s
    return s
def parry_and_thrust(w,m,p,b,pc):
    anim=b.mesh.get_anim_instance()
    yield from until(lambda:b.get_editor_property('bIsAttacking') and anim.montage_get_position(anim.get_current_active_montage())>.85,5)
    press('Parry')
    yield from until(lambda:m.get_current_phase()==P.COMBAT,2)
    assert p.get_editor_property('CurrentHealth')==90 and p.get_editor_property('bHasEmpoweredThrustOpportunity')
    press('Attack')
    yield from until(lambda:b.get_editor_property('CurrentHealth')==270,3)
    assert abs(g.get_global_time_dilation(w)-1)<.01
def case_first_retry():
    w,m,p,b,pc=yield from start_fixture()
    assert m.get_current_phase()==P.BOSS_INTRO
    a=status(w,m,p,b,pc)
    assert a['sequence_active'] and a['player_hidden'] and a['boss_hidden'] and a['ignore_move'] and a['ignore_look']
    assert a['rate']==1 and not a['player_collision'] and not a['boss_collision']
    seq=next((a for a in g.get_all_actors_of_class(w,u.LevelSequenceActor) if a.get_sequence() and a.get_sequence().get_name()=='LS_Entry_v23'),None)
    t=time.monotonic()
    position=p.get_actor_location()
    for key in ('Attack','Roll','Parry'):press(key)
    yield from wait(.2)
    assert p.get_current_action_state()==u.MordenActionState.IDLE and (p.get_actor_location()-position).length()<1
    yield from until(lambda:m.get_current_phase()==P.FIRST_PARRY,15)
    elapsed=time.monotonic()-t
    s=verify_first(w,m,p,b,pc)
    u.log('INTRO_HANDOFF '+str(s))
    assert 9.5<elapsed<12.5,elapsed
    assert (V(*s['camera'])-V(710.269,161.421,119.941)).length()<45,s
    yield from wait(1.25)
    blend=status(w,m,p,b,pc)
    u.log('INTRO_BLEND '+str(blend))
    assert pc.get_view_target()==p,blend
    # Let the first attack miss its parry window and use the existing retry screen.
    def retry_widgets():
        cls=m.get_editor_property('RetryScreenWidgetClass')
        return [a for a in u.ObjectIterator(u.UserWidget) if a.get_class()==cls and a.is_in_viewport()]
    yield from until(lambda:m.get_current_phase()==P.RETRY_SCREEN and retry_widgets(),12)
    assert not next((a for a in g.get_all_actors_of_class(w,u.LevelSequenceActor) if a.get_sequence() and a.get_sequence().get_name()=='LS_Entry_v23'),None)
    retry,=retry_widgets()
    retry.get_editor_property('RetryButton').on_clicked.broadcast()
    old=w
    yield from until(lambda:ed.get_game_world() and ed.get_game_world()!=old and g.get_player_character(ed.get_game_world(),0) and g.get_game_mode(ed.get_game_world()).get_current_phase()==P.FIRST_PARRY,15)
    w,m,p,b,pc=current()
    yield from until(lambda:b.get_editor_property('bIsAttacking'),2)
    restarted=verify_first(w,m,p,b,pc)
    yield from parry_and_thrust(w,m,p,b,pc)
    report.append(dict(case='entry_failure_retry_success',status='PASS',intro_elapsed=elapsed,entry=a,handoff=s,blend=blend,retry=restarted,after_thrust=status(w,m,p,b,pc)))
    save()
    yield from end()
def case_fallback():
    w,m,p,b,pc=yield from start_fixture(True)
    assert m.get_current_phase()==P.FIRST_PARRY
    yield from until(lambda:b.get_editor_property('bIsAttacking'),2)
    s=verify_first(w,m,p,b,pc)
    yield from parry_and_thrust(w,m,p,b,pc)
    report.append(dict(case='missing_sequence_fallback',status='PASS',handoff=s,after_thrust=status(w,m,p,b,pc)))
    save()
    yield from end()
def case_interrupt():
    w,m,p,b,pc=yield from start_fixture()
    assert m.get_current_phase()==P.BOSS_INTRO
    yield from wait(.5)
    m.set_current_phase(P.COMBAT)
    yield from wait(.2)
    s=status(w,m,p,b,pc)
    assert not s['sequence_active'] and not s['player_hidden'] and not s['boss_hidden'],s
    assert s['player_collision'] and s['boss_collision'] and not s['ignore_move'] and not s['ignore_look'] and s['fps']==120,s
    b.set_actor_tick_enabled(False)
    yield from wait(12.2)
    assert m.get_current_phase()==P.COMBAT and not next((a for a in g.get_all_actors_of_class(w,u.LevelSequenceActor) if a.get_sequence() and a.get_sequence().get_name()=='LS_Entry_v23'),None)
    report.append(dict(case='interrupted_intro',status='PASS',after=s,after_watchdog=str(m.get_current_phase())))
    save()
    yield from end()
def run():
    try:
        yield from case_first_retry()
        yield from case_fallback()
        yield from case_interrupt()
        u.log('INTRO_TESTS PASS')
    except Exception:
        report.append(dict(status='FAIL',error=traceback.format_exc()))
        save()
        u.log_error('INTRO_TESTS FAIL '+traceback.format_exc())
        le.editor_request_end_play()
        yield from wait(.5)
    u.unregister_slate_post_tick_callback(handle)
    u.SystemLibrary.quit_editor()
it=run()
def tick(dt):next(it,None)
handle=u.register_slate_post_tick_callback(tick)
