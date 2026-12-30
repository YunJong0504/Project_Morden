"""Standing capsule must be blocked; crouching must pass the corrected 150 cm opening."""
import unreal as u,time,pathlib,json,traceback
ed=u.get_editor_subsystem(u.UnrealEditorSubsystem)
levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
g=u.GameplayStatics
V=u.Vector
out=pathlib.Path(u.Paths.project_saved_dir())/'FinalPatch_20261229'
results={}
def wait(s):
    t=time.monotonic()+s
    while time.monotonic()<t: yield
def until(test,limit=10):
    t=time.monotonic()+limit
    while not test():
        assert time.monotonic()<t,'timeout'
        yield
def run():
    levels.editor_request_begin_play()
    yield from until(lambda:ed.get_game_world() and g.get_player_character(ed.get_game_world(),0))
    w=ed.get_game_world()
    p=g.get_player_character(w,0)
    m=g.get_game_mode(w)
    yield from until(lambda:m.get_current_phase()==u.MordenGamePhase.START_SCREEN)
    m.get_editor_property('StartScreenWidget').get_editor_property('StartButton').on_clicked.broadcast()
    yield from wait(.5)
    sub,=[a for a in u.ObjectIterator(u.EnhancedInputLocalPlayerSubsystem) if a.get_outer().get_name().startswith('LocalPlayer_')]
    crouch=u.load_asset('/Game/ProjectMorden/Input/Actions/IA_Crouch')
    def move_to(pos):
        p.set_actor_location_and_rotation(V(*pos),u.Rotator(),False,True)
        p.character_movement.stop_movement_immediately()
    for pos in [(-10101,-4629,1300),(-6926,-1542,750),(-6245,-4240,700)]:
        move_to(pos)
        yield from wait(.4)
    assert m.get_editor_property('CurrentLesson')==u.MordenLesson.CROUCH
    standing=p.capsule_component.get_scaled_capsule_half_height()*2
    start=p.get_actor_location()
    now=lambda:g.get_time_seconds(w)
    t=now()
    while now()-t<2.5:
        p.add_movement_input(V(.21,-.978,0),1,True)
        yield
    blocked=p.get_actor_location()
    assert not p.get_editor_property('bIsCrouched') and blocked.y>-4630,(start,blocked)
    assert m.get_editor_property('CurrentLesson')==u.MordenLesson.CROUCH
    results['standing']=dict(capsule_height_cm=standing,start=list(start.to_tuple()),blocked=list(blocked.to_tuple()),lesson='Crouch')
    t=now()
    crouched_height=None
    while p.get_actor_location().y>-4800 and now()-t<6:
        sub.inject_input_vector_for_action(crouch,V(1,0,0),[],[])
        p.add_movement_input(V(.21,-.978,0),1,True)
        if p.get_editor_property('bIsCrouched'): crouched_height=p.capsule_component.get_scaled_capsule_half_height()*2
        yield
    passed=p.get_actor_location()
    assert passed.y<=-4800 and crouched_height is not None,(passed,crouched_height)
    assert m.get_editor_property('CurrentLesson')==u.MordenLesson.ROLL
    yield from wait(.6)
    assert not p.get_editor_property('bIsCrouched'),p.get_actor_location()
    results['crouch']=dict(capsule_height_cm=crouched_height,passed=list(passed.to_tuple()),lesson='Roll',stood_after_exit=True)
    results['status']='PASS'
    u.log('PATCH_CROUCH PASS '+str(results))
def runner():
    try: yield from run()
    except Exception:
        results['status']='FAIL'
        results['error']=traceback.format_exc()
        u.log_error('PATCH_CROUCH '+results['error'])
    (out/'crouch_result.json').write_text(json.dumps(results,indent=2),encoding='utf8')
    levels.editor_request_end_play()
    yield from wait(1)
    u.unregister_slate_post_tick_callback(handle)
    u.SystemLibrary.quit_editor()
it=runner()
def tick(dt):next(it,None)
handle=u.register_slate_post_tick_callback(tick)
