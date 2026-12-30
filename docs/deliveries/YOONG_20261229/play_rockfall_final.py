"""PIE rockfall fixture: authored fall, roll, break, fade and previous gameplay rules."""
import unreal as u,time,json,pathlib,traceback
ed=u.get_editor_subsystem(u.UnrealEditorSubsystem)
le=u.get_editor_subsystem(u.LevelEditorSubsystem)
g=u.GameplayStatics
V=u.Vector
E=u.MordenRockfallStage
S=u.MordenActionState
out=pathlib.Path(u.Paths.project_saved_dir())/'RockfallConnection'
result={'rocks':[]}
origins=[(-4870.22,-4175.17,1704.56),(-4789.65,-3483.74,1520.31),(-4832.30,-2871.57,1350.39)]
landings=[(-4870,-4175,542),(-4790,-3514,358),(-4832,-2872,188)]
break_points=[(-4652,870,6),(-4551,925,6),(-4449,931,6)]
break_times=[22.583,16.35,16.8]
def wait(s):
    deadline=time.monotonic()+s
    while time.monotonic()<deadline:yield
def until(test,limit=8):
    deadline=time.monotonic()+limit
    while not test():
        assert time.monotonic()<deadline,'timeout'
        yield
def pos(c):return c.get_socket_location('rock')
def stage(a):return a.get_editor_property('RockStage')
def save():(out/'rock_cases.json').write_text(json.dumps(result,indent=2),encoding='utf8')
def run():
    le.editor_request_begin_play()
    yield from until(lambda:ed.get_game_world() and g.get_player_character(ed.get_game_world(),0))
    w=ed.get_game_world();p=g.get_player_character(w,0);m=g.get_game_mode(w)
    m.get_editor_property('StartScreenWidget').get_editor_property('StartButton').on_clicked.broadcast()
    yield from wait(.3)
    actors=sorted(g.get_all_actors_of_class(w,u.MordenTutorialRockfall),key=lambda a:a.get_editor_property('DeliveredRockIndex'))
    assert len(actors)==3 and [a.get_editor_property('DeliveredRockIndex') for a in actors]==[1,2,3]
    components=[a.get_editor_property('RockVisual') for a in actors]
    clock=lambda:g.get_time_seconds(w)
    timings={}
    for i,(a,c) in enumerate(zip(actors,components)):
        assert abs(a.get_component_by_class(u.SphereComponent).get_scaled_sphere_radius()-500)<.01
        assert stage(a)==E.WAITING and c.get_editor_property('hidden_in_game')
        assert c.get_editor_property('skeletal_mesh_asset').get_name()==f'SK_TutRock_{i+1}'
        assert (c.get_world_location()-V(*origins[i])).length()<.1
        assert c.get_collision_enabled()==u.CollisionEnabled.NO_COLLISION
    for i,(a,c) in enumerate(zip(actors,components)):
        p.character_movement.stop_movement_immediately()
        p.set_actor_location(V(*landings[i])+V(0,0,92),False,True)
        yield from until(lambda:stage(a)==E.FALLING,1)
        t=clock();timings[i]=t
        assert not c.get_editor_property('hidden_in_game')
        start=pos(c)
        samples=[]
        rolled=False
        while stage(a)==E.FALLING:
            elapsed=clock()-t
            assert elapsed<2.0
            if i==2 and elapsed>=1.35 and not rolled:
                sub,=[v for v in u.ObjectIterator(u.EnhancedInputLocalPlayerSubsystem) if v.get_outer().get_name().startswith('LocalPlayer_')]
                sub.inject_input_vector_for_action(u.load_asset('/Game/ProjectMorden/Input/Actions/IA_Roll'),V(1,0,0),[],[])
                rolled=True
            samples.append((elapsed,tuple(pos(c).to_tuple())))
            yield
        assert stage(a)==E.ROLLING
        elapsed=clock()-t
        actual=pos(c)
        u.log('ROCK_LAND '+str((i+1,elapsed,start.to_tuple(),actual.to_tuple(),p.get_current_action_state(),p.get_editor_property('CurrentHealth'))))
        assert abs(elapsed-1.5)<.13,(i,elapsed)
        assert start.z-actual.z>1030,(i,start,actual,samples[::max(1,len(samples)//5)])
        assert (actual-(V(*landings[i])+V(0,0,60))).length()<45,(i,actual,landings[i])
        assert p.get_current_action_state()==(S.ROLLING if rolled else S.HIT_REACT)
        assert p.get_editor_property('CurrentHealth')==90
        result['rocks'].append(dict(index=i+1,landing_s=elapsed,land_bone=actual.to_tuple(),start_bone=start.to_tuple(),immune=rolled,hp=90))
        p.set_actor_location(V(-10150,-6104,1300),False,True)
        yield from until(lambda:p.get_current_action_state()==S.IDLE,4)
        yield from wait(.15)
        p.set_actor_location(V(*landings[i])+V(0,0,92),False,True)
        yield from wait(.2)
        assert stage(a)==E.ROLLING and p.get_current_action_state()==S.IDLE
        p.set_actor_location(V(-10150,-6104,1300),False,True)
    # All tracks are now progressing in one world. Watch actual breakup, fade, and final cleanup.
    broken=set();finished=set()
    deadline=time.monotonic()+35
    while len(finished)<3:
        assert time.monotonic()<deadline
        for i,(a,c) in enumerate(zip(actors,components)):
            if stage(a)==E.BREAKING and i not in broken:
                dt=clock()-timings[i]; actual=pos(c)
                assert abs(dt-break_times[i])<.17,(i,dt)
                assert (actual-(V(*break_points[i])+V(0,0,60))).length()<80,(i,actual)
                broken.add(i);result['rocks'][i].update(break_s=dt,break_bone=actual.to_tuple())
                u.log('ROCK_BREAK '+str((i+1,dt,actual.to_tuple())))
            if stage(a)==E.FINISHED and i not in finished:
                dt=clock()-timings[i]
                assert i in broken and abs(dt-break_times[i]-4.95)<.2
                assert c.get_editor_property('hidden_in_game') and not a.is_actor_tick_enabled()
                finished.add(i);result['rocks'][i]['finished_s']=dt
                u.log('ROCK_FINISH '+str((i+1,dt)))
        yield
    result['pass']=True
    u.log('ROCK_CASES PASS')
def runner():
    try:yield from run()
    except Exception:
        result['error']=traceback.format_exc();u.log_error(result['error'])
    save()
    le.editor_request_end_play()
    yield from wait(1)
    u.unregister_slate_post_tick_callback(handle)
    u.SystemLibrary.quit_editor()
it=runner()
def tick(dt):next(it,None)
handle=u.register_slate_post_tick_callback(tick)
