import time, pathlib, unreal as u, traceback
ed=u.get_editor_subsystem(u.UnrealEditorSubsystem)
le=u.get_editor_subsystem(u.LevelEditorSubsystem)
g=u.GameplayStatics
out=pathlib.Path(u.Paths.project_saved_dir())/'packaging'/'Final_20261230'
def wait(seconds):
    end=time.monotonic()+seconds
    while time.monotonic()<end: yield
def shot(w,name):
    u.SystemLibrary.execute_console_command(w,'Shot SHOWUI filename='+str(out/(name+'.png'))+' -nosuffix')
    yield from wait(1)
def run():
    le.editor_request_begin_play()
    end=time.monotonic()+15
    while not ed.get_game_world() or not g.get_player_character(ed.get_game_world(),0):
        assert time.monotonic()<end
        yield
    w=ed.get_game_world()
    m=g.get_game_mode(w)
    p=g.get_player_character(w,0)
    b=g.get_actor_of_class(w,u.MordenBossCharacter)
    yield from wait(2)
    yield from shot(w,'qa_title')
    m.get_editor_property('StartScreenWidget').get_editor_property('StartButton').on_clicked.broadcast()
    yield from wait(2)
    yield from shot(w,'qa_tutorial')
    p.set_actor_location_and_rotation(b.get_actor_location()+b.get_actor_forward_vector()*500+u.Vector(0,0,-45),u.Rotator(yaw=b.get_actor_rotation().yaw+180),False,True)
    pc=g.get_player_controller(w,0)
    pc.set_control_rotation(u.Rotator(pitch=-8,yaw=b.get_actor_rotation().yaw+180))
    m.set_current_phase(u.MordenGamePhase.COMBAT)
    yield from wait(1)
    yield from shot(w,'qa_arena')
    u.log('VISUAL_QA PASS')
def runner():
    try: yield from run()
    except Exception: u.log_error('VISUAL_QA '+traceback.format_exc())
    le.editor_request_end_play()
    yield from wait(1)
    u.unregister_slate_post_tick_callback(handle)
    u.SystemLibrary.quit_editor()
it=runner()
def tick(dt): next(it,None)
handle=u.register_slate_post_tick_callback(tick)
