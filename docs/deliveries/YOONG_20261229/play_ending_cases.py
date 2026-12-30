"""Focused PIE checks: ending playback failure, stopping a sequence, interruption cleanup."""
import unreal as u, time, pathlib, json, traceback
out=pathlib.Path(u.Paths.project_saved_dir())/'EndingConnection'
ed=u.get_editor_subsystem(u.UnrealEditorSubsystem)
le=u.get_editor_subsystem(u.LevelEditorSubsystem)
g=u.GameplayStatics
P=u.MordenGamePhase
E=u.MordenEndingStage
report=[]
def wait(s):
    end=time.monotonic()+s
    while time.monotonic()<end: yield
def until(test,limit=12):
    end=time.monotonic()+limit
    while not test():
        assert time.monotonic()<end,'timeout'
        yield
def save():
    (out/'ending_cases.json').write_text(json.dumps(report,indent=2),encoding='utf8')
def start():
    le.editor_request_begin_play()
    yield from until(lambda:ed.get_game_world() and g.get_player_character(ed.get_game_world(),0))
    yield from wait(.3)
    w=ed.get_game_world()
    m=g.get_game_mode(w)

    p=g.get_player_character(w,0)
    b=g.get_actor_of_class(w,u.MordenBossCharacter)
    pc=g.get_player_controller(w,0)
    m.get_editor_property('StartScreenWidget').get_editor_property('StartButton').on_clicked.broadcast()
    yield from until(lambda:m.get_current_phase()==P.TUTORIAL)
    u.SystemLibrary.execute_console_command(w,'t.MaxFPS 120')
    m.set_current_phase(P.COMBAT)
    return w,m,p,b,pc
def kill(w,m,p,b,pc):
    assert g.apply_damage(b,500,pc,p,u.DamageType)>0
    assert m.get_current_phase()==P.ENDING and b.get_editor_property('CurrentHealth')==0
    assert pc.is_move_input_ignored() and pc.is_look_input_ignored()
    assert g.apply_damage(b,500,pc,p,u.DamageType)==0
    m.handle_ending_finished()
    assert m.get_current_phase()==P.ENDING and not m.get_editor_property('EndScreenWidget')
def stage(m):
    return m.get_editor_property('EndingStage')
def finish():
    le.editor_request_end_play()
    yield from until(lambda:not ed.get_game_world())
    yield from wait(.3)
def assert_cleanup(m,p,b,pc,keep_locked):
    assert not m.get_editor_property('EndingSequencePlayer') and not m.get_editor_property('EndingSequenceActor')
    assert not m.get_editor_property('EndingCreditsWidget') and not m.get_editor_property('EndingAudio')
    assert stage(m)==E.INACTIVE
    assert pc.is_move_input_ignored()==keep_locked and pc.is_look_input_ignored()==keep_locked
    assert not p.get_editor_property('hidden') and not b.get_editor_property('hidden')
    assert u.SystemLibrary.get_console_variable_float_value('t.MaxFPS')==120
def case_interrupt():
    w,m,p,b,pc=yield from start()
    kill(w,m,p,b,pc)
    yield from until(lambda:stage(m)==E.CINEMATIC)
    seq=m.get_editor_property('EndingSequenceActor').get_sequence()
    assert seq.get_name()=='LS_Ending_v22'
    yield from wait(.4)
    assert p.get_editor_property('hidden') and b.get_editor_property('hidden')
    m.set_current_phase(P.COMBAT)
    yield from wait(.4)
    assert_cleanup(m,p,b,pc,False)
    assert m.get_editor_property('GameHUDWidget').is_in_viewport()
    yield from wait(1)
    assert m.get_current_phase()==P.COMBAT
    report.append(dict(case='interrupt_cinematic',status='PASS'))
    save()
    yield from finish()
def case_missing_both():
    w,m,p,b,pc=yield from start()
    assert u.load_asset('/Game/ProjectMorden/Cinematics/Ending_20261227/LS_Ending_v22')
    m.set_editor_property('EndingSequence',None)
    assert u.load_asset('/Game/ProjectMorden/Cinematics/Epilogue_20261226/LS_Epilogue_v01')
    m.set_editor_property('EpilogueSequence',None)
    assert not m.get_editor_property('EndingSequence') and not m.get_editor_property('EpilogueSequence')
    kill(w,m,p,b,pc)
    yield from until(lambda:stage(m)==E.CREDITS)
    panel=m.get_editor_property('EndingCreditsWidget')
    assert panel and panel.is_in_viewport()
    assert not m.get_editor_property('EndingSequenceActor')
    panel.request_skip()
    yield from wait(.25)
    assert stage(m)==E.CREDITS and panel.is_in_viewport()
    panel.request_skip()
    yield from until(lambda:m.get_current_phase()==P.END_SCREEN,5)
    assert_cleanup(m,p,b,pc,True)
    assert m.get_editor_property('EndScreenWidget').is_in_viewport()
    report.append(dict(case='missing_ending_and_epilogue',status='PASS'))
    save()
    yield from finish()
def case_missing_ending():
    w,m,p,b,pc=yield from start()
    assert u.load_asset('/Game/ProjectMorden/Cinematics/Ending_20261227/LS_Ending_v22')
    m.set_editor_property('EndingSequence',None)
    assert not m.get_editor_property('EndingSequence')
    kill(w,m,p,b,pc)
    yield from until(lambda:stage(m)==E.CREDITS)
    assert m.get_editor_property('EndingCreditsWidget').is_in_viewport()
    m.set_current_phase(P.COMBAT)
    yield from wait(.3)
    assert_cleanup(m,p,b,pc,False)
    report.append(dict(case='missing_ending_interrupt_credits',status='PASS'))
    save()
    yield from finish()
def case_skip_real_epilogue():
    w,m,p,b,pc=yield from start()
    kill(w,m,p,b,pc)
    yield from until(lambda:stage(m)==E.CINEMATIC)
    yield from wait(.3)
    m.get_editor_property('EndingSequencePlayer').stop()
    yield from until(lambda:stage(m)==E.CREDITS)
    panel=m.get_editor_property('EndingCreditsWidget')
    panel.request_skip()
    yield from wait(3.2)
    panel.request_skip()
    yield from wait(.3)
    assert stage(m)==E.CREDITS
    panel.request_skip()
    yield from until(lambda:stage(m)==E.EPILOGUE)
    assert not panel.is_in_viewport()
    assert m.get_editor_property('EndingSequenceActor').get_sequence().get_name()=='LS_Epilogue_v01'
    yield from until(lambda:m.get_current_phase()==P.END_SCREEN,12)
    assert_cleanup(m,p,b,pc,True)
    screen=m.get_editor_property('EndScreenWidget')
    assert screen and screen.is_in_viewport()
    m.handle_ending_finished()
    assert m.get_editor_property('EndScreenWidget')==screen
    screen.get_editor_property('RetryButton').on_clicked.broadcast()
    yield from until(lambda:ed.get_game_world() and g.get_game_mode(ed.get_game_world()) and g.get_game_mode(ed.get_game_world())!=m)
    new_world=ed.get_game_world()
    new_mode=g.get_game_mode(new_world)
    yield from until(lambda:new_mode.get_current_phase()==P.FIRST_PARRY)
    assert g.get_player_character(new_world,0).get_editor_property('CurrentHealth')==90
    assert g.get_actor_of_class(new_world,u.MordenBossCharacter).get_editor_property('CurrentHealth')==300
    assert stage(new_mode)==E.INACTIVE and not new_mode.get_editor_property('EndScreenWidget')
    report.append(dict(case='skip_confirm_timeout_then_real_epilogue',status='PASS'))
    save()
    yield from finish()
def run():
    try:
        if '-MissingAssets' in u.SystemLibrary.get_command_line():
            yield from case_missing_both()
            yield from case_missing_ending()
        else:
            yield from case_interrupt()
            yield from case_skip_real_epilogue()
        u.log('ENDING_CASES PASS')
    except Exception:
        report.append(dict(status='FAIL',error=traceback.format_exc()))
        save()
        u.log_error('ENDING_CASES FAIL '+traceback.format_exc())
        le.editor_request_end_play()
        yield from wait(1)
    u.unregister_slate_post_tick_callback(handle)
    u.SystemLibrary.quit_editor()
it=run()
def tick(dt): next(it,None)
handle=u.register_slate_post_tick_callback(tick)
