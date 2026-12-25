import unreal as u
import time, traceback, pathlib, json

root = pathlib.Path(u.Paths.project_dir())
level = u.get_editor_subsystem(u.LevelEditorSubsystem)
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
result = dict(checks=[], errors=[], samples={})
S = u.MordenActionState
G = u.GameplayStatics


def check(name, ok, detail=''):
    if not ok:
        raise AssertionError(f'{name}: {detail}')
    result['checks'].append(name)
    u.log('STATE_OK ' + name)


def wait_for(condition, seconds=4):
    end = time.monotonic() + seconds
    while not condition():
        if time.monotonic() > end:
            raise TimeoutError(str(result['checks'][-3:]))
        yield


def sleep(seconds):
    end = time.monotonic() + seconds
    yield from wait_for(lambda: time.monotonic() >= end, seconds+2)


D = u.MordenDashState
V = u.Vector


def run():
    yield from sleep(2)
    for case in ('east','west','north','south','wall','open','hit','roll'):
        arena=case in ('east','west','north','south')
        if case=='east':
            assert u.EditorLoadingAndSavingUtils.load_map('/Game/ProjectMorden/Maps/L_Morden_Main')
        if case=='wall':
            assert u.EditorLoadingAndSavingUtils.load_map('/Game/ProjectMorden/Maps/Tests/L_ArenaEntrance_Test')
        level.editor_request_begin_play()
        yield from wait_for(lambda: editor.get_game_world() and G.get_player_character(editor.get_game_world(),0))
        yield from sleep(0.15 if arena else 1)
        world=editor.get_game_world()
        gm=G.get_game_mode(world)
        if not arena:
            gm.get_editor_property('StartScreenWidget').get_editor_property('StartButton').on_clicked.broadcast()
        p=G.get_player_character(world,0)
        b=G.get_actor_of_class(world,u.MordenBossCharacter)
        pc=G.get_player_controller(world,0)
        clock=lambda: G.get_time_seconds(world)
        phase=lambda: b.get_editor_property('CurrentDashState')
        hp=lambda: p.get_editor_property('CurrentHealth')
        bhp=lambda: b.get_editor_property('CurrentHealth')
        loc=b.get_actor_location
        speed=b.character_movement.max_walk_speed
        z=loc().z
        zp=p.get_actor_location().z
        def move(actor,x,y,sweep=False):
            actor.set_actor_location(V(x,y,z if actor==b else zp),sweep,True)
        def damage(amount=10):
            return G.apply_damage(b,amount,pc,p,u.DamageType)
        def verify(name,cond,detail=''):
            check(case+'_'+name,cond,detail)
        def until(state,limit=3):
            yield from wait_for(lambda: phase()==state,limit)
        data=result['samples'][case]={}
        radius=b.capsule_component.get_scaled_capsule_radius()
        if arena:
            axis={'east':(1,0,0),'west':(-1,0,180),'north':(0,1,90),'south':(0,-1,-90)}
            dx,dy,yaw=axis[case]
            project=lambda:loc().x*dx+loc().y*dy
            data['initial_attack']=b.get_editor_property('bIsAttacking')
            move(p,-700,-700)
            move(b,0,0)
            move(b,dx*3000,dy*3000,True)
            bound=project()
            data['sweep_limit']=round(bound,2)
            verify('boundary_found',1800<bound<2600,(case,bound,loc()))
            # Short sweep avoids the larger pullback tolerance of a 30 m sweep.
            move(b,dx*(bound-100),dy*(bound-100))
            move(b,dx*(bound+100),dy*(bound+100),True)
            bound=project()
            move(b,dx*(bound-460),dy*(bound-460))
            b.set_actor_rotation(u.Rotator(0,0,yaw),True)
            move(p,dx*(bound-70),dy*(bound-70))
        elif case=='wall':
            move(b,800,-120)
            move(p,800,140)
            bound=225-radius
        else:
            move(b,850,0)
            move(p,330,0)
        gm.set_current_phase(u.MordenGamePhase.COMBAT)
        yield from until(D.TELEGRAPH,5)
        t=clock()
        start=loc()
        verify('telegraph_damage',damage()==10 and bhp()==290)
        verify('telegraph_config',abs(b.get_editor_property('DashTelegraphDuration')-2.75)<0.001)
        if case=='wall':
            # Verify tracking still runs beyond the old one-second warning.
            yield from wait_for(lambda:clock()-t>1.2)
            move(p,1000,140)
            yield from wait_for(lambda:clock()-t>1.7)
            verify('late_tracking',b.get_actor_forward_vector().x>0.5)
            move(p,800,140)
        yield from until(D.WAITING,5)
        verify('telegraph_duration',abs(clock()-t-2.75)<0.05,clock()-t)
        data['telegraph']=round(clock()-t,3)
        verify('stationary',(loc()-start).length()<5,(start,loc()))
        direction=b.get_editor_property('DashDirection')
        verify('wait_damage',damage()==10 and bhp()==280)
        if case=='wall':move(p,-1200,0)
        if arena:move(p,0,0)
        if case=='open':move(p,-1250,0)
        t=clock()
        yield from until(D.DASHING)
        data['wait']=round(clock()-t,3)
        verify('wait_duration',abs(clock()-t-0.15)<0.05)
        verify('locked', (b.get_editor_property('DashDirection')-direction).length()<0.001)
        verify('immune',damage(500)==0 and bhp()==280 and phase()==D.DASHING)
        t=clock()
        changes=[]
        previous=hp()
        peak=-1e6
        max_radius=0
        rolling=False
        contact=False
        while phase()==D.DASHING:
            if clock()-t>2:raise RuntimeError('stuck dash')
            if arena or case=='wall':
                max_radius=max(max_radius,(loc().x**2+loc().y**2)**0.5)
                peak=max(peak,project() if arena else loc().y)
            if case=='roll' and not rolling and clock()-t>0.22:
                sub,=[a for a in u.ObjectIterator(u.EnhancedInputLocalPlayerSubsystem)
                      if a.get_outer().get_name().startswith('LocalPlayer_')]
                sub.inject_input_vector_for_action(u.load_asset('/Game/ProjectMorden/Input/Actions/IA_Roll'),V(1,0,0),[],[])
                rolling=True
            if p.get_current_action_state()==S.ROLLING and (loc()-p.get_actor_location()).length()<125:
                contact=True
            if hp()!=previous:
                changes.append(hp())
                previous=hp()
            yield
        data.update(duration=round(clock()-t,3),hp_changes=changes,distance=round((loc()-start).length(),2))
        verify('recovery',phase()==D.RECOVERY)
        verify('duration',abs(clock()-t-1.283)<0.05)
        if case=='open':
            verify('distance',abs(data['distance']-920)<2,data)
            verify('clear_path',not changes and hp()==90)
        verify('speed',abs(b.character_movement.max_walk_speed-speed)<0.1)
        verify('vulnerable_again',damage()==10 and bhp()==270)
        if arena or case=='wall':
            data.update(limit=round(bound,2),peak=round(peak,2))
            if arena:
                data['max_radius']=round(max_radius,2)
                verify('inside',max_radius+radius<2250,data)
            verify('blocked',bound-10<peak<bound+10,data)
            verify('ground',abs(loc().z-z)<10,loc())
        if case=='hit':
            verify('single_damage',changes==[60] and hp()==60,data)
        if case=='roll':
            data['rolling_contact']=contact
            verify('roll_overlap',contact,data)
            verify('no_roll_damage',hp()==90 and not changes,data)
        t=clock()
        stop=loc()
        horizontal=0
        vertical=0
        while phase()==D.RECOVERY:
            delta=loc()-stop
            horizontal=max(horizontal,(delta.x**2+delta.y**2)**0.5)
            vertical=max(vertical,abs(delta.z))
            if clock()-t>2:raise RuntimeError('stuck recovery')
            yield
        data.update(recovery_xy=round(horizontal,2),recovery_z=round(vertical,2))
        data['recovery']=round(clock()-t,3)
        verify('recovery_time',abs(clock()-t-0.8)<0.05)
        verify('stop',horizontal<4 and vertical<10,data)
        verify('cleared',b.get_editor_property('DashDirection').length()<0.001)
        t=clock()
        b.start_dash()
        verify('cooldown_start',phase()!=D.TELEGRAPH)
        if case=='wall':
            yield from wait_for(lambda:clock()-t>1.6)
            verify('walk_restored',loc().x<stop.x-25,(loc(),stop))
            yield from wait_for(lambda:clock()-t>9.85,11)
            b.start_dash()
            verify('cooldown_late',phase()!=D.TELEGRAPH)
            yield from until(D.TELEGRAPH,1)
            data['cooldown']=round(clock()-t,3)
            verify('next_dash',abs(clock()-t-10)<0.05,data)
        level.editor_request_end_play()
        yield from sleep(1.5)
        verify('stopped',not level.is_in_play_in_editor())
    result['success']=True


runner=run()
ending=None
def tick(dt):
    global ending
    if ending is not None:
        if time.monotonic()-ending>2:
            (root/'Saved/boss_dash.json').write_text(json.dumps(result,indent=2),encoding='utf-8')
            u.unregister_slate_post_tick_callback(handle)
            u.SystemLibrary.quit_editor()
        return
    try:
        next(runner)
        return
    except StopIteration:
        pass
    except Exception:
        result['errors'].append(traceback.format_exc())
        u.log_error(result['errors'][-1])
    level.editor_request_end_play()
    ending=time.monotonic()

handle=u.register_slate_post_tick_callback(tick)
