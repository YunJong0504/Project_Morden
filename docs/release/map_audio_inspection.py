"""Inspect shipped sound cues and animation notifies in a runtime PIE world."""
import unreal as u, time, pathlib, json, traceback
ed=u.get_editor_subsystem(u.UnrealEditorSubsystem)
levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
game=u.GameplayStatics
out=pathlib.Path(u.Paths.project_saved_dir())/'FinalRegression_20261231'
def describe_sound(sound):
    if not sound: return None
    return sound.get_name()
def wait(s):
    end=time.monotonic()+s
    while time.monotonic()<end: yield
def collect():
    levels.editor_request_begin_play()
    end=time.monotonic()+15
    while not ed.get_game_world() or not game.get_player_character(ed.get_game_world(),0):
        assert time.monotonic()<end
        yield
    yield from wait(.5)
    w=ed.get_game_world()
    m=game.get_game_mode(w)
    m.get_editor_property('StartScreenWidget').get_editor_property('StartButton').on_clicked.broadcast()
    yield from wait(.5)
    sounds=[]
    for a in game.get_all_actors_of_class(w,u.AmbientSound):
        c=a.get_component_by_class(u.AudioComponent)
        sounds.append(dict(name=a.get_name(),label=a.get_actor_label(),location=list(a.get_actor_location().to_tuple()),sound=describe_sound(c.get_editor_property('sound')),auto_activate=c.get_editor_property('auto_activate'),playing=c.is_playing(),attenuation=describe_sound(c.get_editor_property('attenuation_settings')),tags=[str(t) for t in a.get_editor_property('tags')]))
    clips={}
    registry=u.AssetRegistryHelpers.get_asset_registry()
    for folder in ('Player','Boss'):
        for data in registry.get_assets_by_path('/Game/ProjectMorden/Animations/'+folder,False):
            seq=data.get_asset()
            if not isinstance(seq,u.AnimSequence): continue
            items=[]
            for event in u.AnimationLibrary.get_animation_notify_events(seq):
                obj=event.get_editor_property('notify')
                state=event.get_editor_property('notify_state_class')
                row=dict(name=str(event.get_editor_property('notify_name')),klass=obj.get_class().get_name() if obj else (state.get_class().get_name() if state else 'event'))
                if obj:
                    try: row['sound']=describe_sound(obj.get_editor_property('sound'))
                    except Exception: pass
                items.append(row)
            clips[seq.get_name()]=items
    (out/'map_audio_inspection.json').write_text(json.dumps(dict(actors=sounds,clips=clips),ensure_ascii=False,indent=2),encoding='utf8')
    u.log('MAP_AUDIO PASS '+str((len(sounds),len(clips))))
def run():
    try: yield from collect()
    except Exception: u.log_error('MAP_AUDIO '+traceback.format_exc())
    levels.editor_request_end_play()
    yield from wait(1)
    u.unregister_slate_post_tick_callback(handle)
    u.SystemLibrary.quit_editor()
it=run()
def tick(dt): next(it,None)
handle=u.register_slate_post_tick_callback(tick)
