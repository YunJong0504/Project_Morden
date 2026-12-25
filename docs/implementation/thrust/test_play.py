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


def run():
    yield from sleep(2)
    level.editor_request_begin_play()
    yield from sleep(1)
    for case in ('hit','miss','expire','interrupt'):
        G.get_game_mode(editor.get_game_world()).restart_current_level()
        yield from sleep(1)
        w=editor.get_game_world()
        gm=G.get_game_mode(w)
        p=G.get_player_character(w,0)
        b=G.get_actor_of_class(w,u.MordenBossCharacter)
        sub,=[a for a in u.ObjectIterator(u.EnhancedInputLocalPlayerSubsystem)
              if a.get_outer().get_name().startswith('LocalPlayer_')]
        actions={a:u.load_asset('/Game/ProjectMorden/Input/Actions/IA_'+a) for a in ['Attack','Parry']}
        def press(a):
            sub.inject_input_vector_for_action(actions[a],u.Vector(1,0,0),[],[])
        def verify(name,ok,detail=''):
            check(case+'_'+name,ok,detail)
        has=lambda:p.get_editor_property('bHasEmpoweredThrustOpportunity')
        strong=lambda:p.get_editor_property('bIsCurrentAttackEmpowered')
        hp=lambda:b.get_editor_property('CurrentHealth')
        reacting=lambda:b.get_editor_property('bIsParryReacting')
        state=p.get_current_action_state
        verify('reset',not has() and not strong() and hp()==300)
        b.set_actor_location(u.Vector(640,0,b.get_actor_location().z),False,True)
        anim=b.mesh.get_anim_instance()
        montage=b.get_editor_property('AttackMontage')
        yield from wait_for(lambda:anim.montage_get_position(montage)>=0.95,6)
        press('Parry')
        yield from wait_for(has,1)
        verify('grant',reacting() and not strong() and gm.get_current_phase()==u.MordenGamePhase.COMBAT)
        if case=='expire':
            yield from wait_for(lambda:not reacting())
            verify('expired',not has() and not strong())
        else:
            if case=='miss':
                p.set_actor_location(u.Vector(-50,0,p.get_actor_location().z),False,True)
            press('Attack')
            yield from wait_for(lambda:state()==S.ATTACKING,0.5)
            verify('consumed',strong() and not has())
            if case=='interrupt':
                G.apply_damage(p,10,b.get_controller(),b,u.DamageType)
                verify('cancel',state()==S.HIT_REACT and not strong() and not has())
            frames=0
            started=time.monotonic()
            while state()!=S.IDLE:
                if time.monotonic()-started>3:raise TimeoutError(case)
                if p.get_editor_property('bIsAttackWindowActive'):frames+=1
                if case=='hit' and time.monotonic()-started<0.5:
                    press('Attack')
                    yield
                yield
            result['samples'][case]=[hp(),frames]
            verify('damage',hp()==(270 if case=='hit' else 300),result['samples'][case])
            verify('cleared',not has() and not strong())
            if case!='interrupt':verify('multiple_frames',frames>1)
            if case=='miss':verify('still_reacting',reacting())
        # Put the target in reach for a second real sword trace.
        p.set_actor_location(u.Vector(b.get_actor_location().x-150,0,p.get_actor_location().z),False,True)
        before=hp()
        press('Attack')
        yield from wait_for(lambda:state()==S.ATTACKING,0.5)
        verify('normal_selected',not strong() and not has())
        yield from wait_for(lambda:state()==S.IDLE)
        verify('normal_damage',before-hp()==10,(before,hp()))

    result['success']=True


runner=run()
ending=None
def tick(dt):
    global ending
    if ending is not None:
        if time.monotonic()-ending>2:
            (root/'Saved/thrust.json').write_text(json.dumps(result,indent=2),encoding='utf-8')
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
