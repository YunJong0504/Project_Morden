"""PIE audio and atmosphere test with the audio device enabled."""
import unreal as u,time,json,pathlib,traceback
ed=u.get_editor_subsystem(u.UnrealEditorSubsystem)
le=u.get_editor_subsystem(u.LevelEditorSubsystem)
g=u.GameplayStatics
P=u.MordenGamePhase
E=u.MordenEndingStage
V=u.Vector
out=pathlib.Path(u.Paths.project_saved_dir())/'AudioPresentation'
result=[]
def wait(s):
    end=time.monotonic()+s
    while time.monotonic()<end:yield
def until(test,limit=10):
    end=time.monotonic()+limit
    while not test():
        assert time.monotonic()<end,'timeout'
        yield
def save():(out/'audio_cases.json').write_text(json.dumps(result,indent=2),encoding='utf8')
def sound_name(comp):
    if not comp:return ''
    snd=comp.get_editor_property('sound')
    return snd.get_name() if snd else ''
def bg(m):return m.get_editor_property('BackgroundMusic')
def end_audio(m):return m.get_editor_property('EndingAudio')
def assert_music(m,name):
    c=bg(m)
    assert sound_name(c)==name,(name,sound_name(c))
    assert c.is_playing(),name
def lights(w):
    fog,=[a.get_component_by_class(u.ExponentialHeightFogComponent) for a in g.get_all_actors_of_class(w,u.ExponentialHeightFog) if a.actor_has_tag('ARENA_LIGHT')]
    sun,=[a.get_component_by_class(u.DirectionalLightComponent) for a in g.get_all_actors_of_class(w,u.DirectionalLight) if a.actor_has_tag('ARENA_LIGHT')]
    return fog,sun
def light_values(w):
    f,s=lights(w)
    return (f.get_editor_property('fog_density'),s.get_editor_property('intensity'))
def press(key):
    sub,=[x for x in u.ObjectIterator(u.EnhancedInputLocalPlayerSubsystem) if x.get_outer().get_name().startswith('LocalPlayer_')]
    sub.inject_input_vector_for_action(u.load_asset('/Game/ProjectMorden/Input/Actions/IA_'+key),V(1,0,0),[],[])
def begin():
    le.editor_request_begin_play()
    yield from until(lambda:ed.get_game_world() and g.get_player_character(ed.get_game_world(),0))
    yield from wait(.4)
    w=ed.get_game_world();m=g.get_game_mode(w);p=g.get_player_character(w,0);b=g.get_actor_of_class(w,u.MordenBossCharacter);pc=g.get_player_controller(w,0)
    assert m.get_current_phase()==P.START_SCREEN
    assert_music(m,'MUS_Title_Loop_v10')
    m.set_title_credits_music(True)
    yield from wait(.35)
    assert_music(m,'MUS_Credits_v06')
    m.set_title_credits_music(False)
    yield from wait(.35)
    assert_music(m,'MUS_Title_Loop_v10')
    m.get_editor_property('StartScreenWidget').get_editor_property('StartButton').on_clicked.broadcast()
    yield from until(lambda:m.get_current_phase()==P.TUTORIAL)
    assert not bg(m)
    assert abs(light_values(w)[0]-.065)<.001 and abs(light_values(w)[1]-1)<.001
    return w,m,p,b,pc
def parry(w,m,p,b,pc):
    target=b.get_actor_location()+b.get_actor_forward_vector()*219
    p.set_actor_location_and_rotation(V(target.x,target.y,99),u.Rotator(yaw=b.get_actor_rotation().yaw+180),False,True)
    p.character_movement.stop_movement_immediately()
    m.set_current_phase(P.FIRST_PARRY)
    assert not bg(m)
    b.start_attack()
    anim=b.mesh.get_anim_instance()
    yield from until(lambda:b.get_editor_property('bIsAttacking') and anim.montage_get_position(anim.get_current_active_montage())>.85)
    press('Parry')
    yield from until(lambda:m.get_current_phase()==P.COMBAT)
    assert_music(m,'MS_MUS_Boss_v19')
    yield from wait(1.2)
    f,s=light_values(w)
    assert abs(f-.020)<.001 and abs(s-.5)<.01,(f,s)
def end():
    le.editor_request_end_play()
    yield from until(lambda:not ed.get_game_world())
    yield from wait(.3)
def case_ending():
    w,m,p,b,pc=yield from begin()
    yield from parry(w,m,p,b,pc)
    assert g.apply_damage(b,500,pc,p,u.DamageType)>0
    assert m.get_current_phase()==P.ENDING and not bg(m)
    yield from until(lambda:sound_name(bg(m))=='MUS_Victory_v07',4)
    assert_music(m,'MUS_Victory_v07')
    yield from until(lambda:m.get_editor_property('EndingStage')==E.CINEMATIC,7)
    assert not bg(m)
    f,s=light_values(w)
    assert abs(f-.065)<.001,(f,s)
    cinematic_sun=s  # The authored sequence animates the sun after the map defaults are restored.
    yield from wait(.4)
    m.get_editor_property('EndingSequencePlayer').stop()
    yield from until(lambda:m.get_editor_property('EndingStage')==E.CREDITS)
    f,s=light_values(w)
    assert abs(f-.065)<.001 and abs(s-1)<.01,(f,s)
    assert sound_name(end_audio(m))=='MUS_Credits_v06' and end_audio(m).is_playing()
    panel=m.get_editor_property('EndingCreditsWidget')
    panel.request_skip();yield from wait(.2);panel.request_skip()
    yield from until(lambda:m.get_editor_property('EndingStage')==E.EPILOGUE)
    assert sound_name(end_audio(m))=='SW_Epilogue_SFX_v2' and end_audio(m).is_playing()
    yield from until(lambda:m.get_current_phase()==P.END_SCREEN,12)
    assert not bg(m) and not end_audio(m)
    result.append(dict(case='title_credits_combat_victory_ending',status='PASS',combat_fog=.02,combat_sun=.5,cinematic_sun=cinematic_sun,restored_fog=f,restored_sun=s))
    save();yield from end()
def case_death():
    w,m,p,b,pc=yield from begin()
    yield from parry(w,m,p,b,pc)
    assert g.apply_damage(p,100,b.get_controller(),b,u.DamageType)>0
    assert not bg(m)
    yield from until(lambda:m.get_current_phase()==P.RETRY_SCREEN,8)
    klass=m.get_editor_property('RetryScreenWidgetClass')
    panel,=[x for x in u.ObjectIterator(u.UserWidget) if x.get_class()==klass and x.is_in_viewport()]
    assert panel and panel.is_in_viewport()
    panel.get_editor_property('RetryButton').on_clicked.broadcast()
    yield from until(lambda:ed.get_game_world() and g.get_game_mode(ed.get_game_world()) and g.get_game_mode(ed.get_game_world())!=m)
    new=ed.get_game_world();mode=g.get_game_mode(new)
    yield from until(lambda:mode.get_current_phase()==P.FIRST_PARRY)
    assert not bg(mode) and not end_audio(mode)
    assert abs(light_values(new)[0]-.065)<.001 and abs(light_values(new)[1]-1)<.01
    assert g.get_player_character(new,0).get_editor_property('CurrentHealth')==90
    result.append(dict(case='death_retry_music_and_atmosphere',status='PASS'))
    save();yield from end()
def run():
    try:
        yield from case_ending()
        yield from case_death()
        u.log('AUDIO_CASES PASS')
    except Exception:
        result.append(dict(status='FAIL',error=traceback.format_exc()));save();u.log_error('AUDIO_CASES FAIL '+traceback.format_exc())
        le.editor_request_end_play();yield from wait(1)
    u.unregister_slate_post_tick_callback(handle);u.SystemLibrary.quit_editor()
it=run()
def tick(dt):next(it,None)
handle=u.register_slate_post_tick_callback(tick)
