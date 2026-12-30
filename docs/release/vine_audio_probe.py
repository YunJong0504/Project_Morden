"""Verify accepted two-hit vine audio and map sound reset with the audio device."""
import time, json, pathlib, traceback
import unreal as u
ed=u.get_editor_subsystem(u.UnrealEditorSubsystem)
levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
game=u.GameplayStatics
out=pathlib.Path(u.Paths.project_saved_dir())/'FinalRegression_20261231'
results=[]
def until(predicate, timeout=10):
    end=time.monotonic()+timeout
    while not predicate():
        assert time.monotonic()<end,'timeout'
        yield
def wait(seconds):
    end=time.monotonic()+seconds
    while time.monotonic()<end: yield
def component(w,name):
    matches=[]
    for actor in game.get_all_actors_of_class(w,u.AmbientSound):
        comp=actor.get_component_by_class(u.AudioComponent)
        sound=comp.get_editor_property('sound')
        if sound and sound.get_name()==name: matches.append(comp)
    assert len(matches)==1,(name,len(matches))
    return matches[0]
def begin():
    levels.editor_request_begin_play()
    yield from until(lambda:ed.get_game_world() and game.get_player_character(ed.get_game_world(),0))
    w=ed.get_game_world()
    m=game.get_game_mode(w)
    yield from until(lambda:m.get_current_phase()==u.MordenGamePhase.START_SCREEN)
    m.get_editor_property('StartScreenWidget').get_editor_property('StartButton').on_clicked.broadcast()
    yield from until(lambda:m.get_current_phase()==u.MordenGamePhase.TUTORIAL)
    p=game.get_player_character(w,0)
    gate,=[a for a in game.get_all_actors_of_class(w,u.MordenTutorialVine) if a.actor_has_tag('MordenVineGate')]
    hit=component(w,'SFX_Temp_B3_VineHit_01')
    cut=component(w,'SFX_Temp_B4_VineCut_01')
    assert not hit.is_playing() and not cut.is_playing() and gate.get_actor_enable_collision()
    return w,m,p,gate,hit,cut
def end():
    levels.editor_request_end_play()
    yield from until(lambda:not ed.get_game_world())
    yield from wait(.4)
def run():
    w,m,p,gate,hit,cut=yield from begin()
    pc=game.get_player_controller(w,0)
    p.set_actor_location(u.Vector(-3490,0,95),False,True)
    yield from wait(.7)
    assert game.apply_damage(gate,0,pc,p,u.DamageType)==0
    assert not hit.is_playing() and not cut.is_playing()
    assert game.apply_damage(gate,10,pc,p,u.DamageType)==10
    yield from until(hit.is_playing,2)
    assert gate.get_actor_enable_collision() and not cut.is_playing()
    results.append({'event':'first accepted hit','hit_playing':True,'cut_playing':False,'collision':True})
    yield from until(lambda:not hit.is_playing(),4)
    assert game.apply_damage(gate,10,pc,p,u.DamageType)==10
    yield from until(cut.is_playing,2)
    assert not gate.get_actor_enable_collision()
    assert game.apply_damage(gate,10,pc,p,u.DamageType)==0
    results.append({'event':'second accepted hit','hit_playing':False,'cut_playing':True,'collision':False,'extra_damage':0})
    yield from end()
    w,m,p,gate,hit,cut=yield from begin()
    results.append({'event':'new PIE','hit_playing':False,'cut_playing':False,'collision':True})
    yield from end()
    u.log('VINE_AUDIO PASS')
def runner():
    try:
        yield from run()
        results.append({'status':'PASS'})
    except Exception:
        results.append({'status':'FAIL','error':traceback.format_exc()})
        u.log_error('VINE_AUDIO '+traceback.format_exc())
        levels.editor_request_end_play()
        yield from wait(1)
    (out/'vine_audio_cases.json').write_text(json.dumps(results,indent=2),encoding='utf8')
    u.unregister_slate_post_tick_callback(handle)
    u.SystemLibrary.quit_editor()
it=runner()
def tick(dt):next(it,None)
handle=u.register_slate_post_tick_callback(tick)
