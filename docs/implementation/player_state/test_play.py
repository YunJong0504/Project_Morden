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
    yield from sleep(2)
    world = editor.get_game_world()
    gm = G.get_game_mode(world)
    gm.get_editor_property('StartScreenWidget').get_editor_property('StartButton').on_clicked.broadcast()
    yield from sleep(0.5)
    p = G.get_player_character(world, 0)
    boss = G.get_actor_of_class(world, u.MordenBossCharacter)
    check('isolated', gm.get_current_phase()==u.MordenGamePhase.TUTORIAL and boss)
    inp, = [x for x in u.ObjectIterator(u.EnhancedInputLocalPlayerSubsystem)
            if x.get_outer().get_name().startswith('LocalPlayer_')]
    actions = {a:u.load_asset('/Game/ProjectMorden/Input/Actions/IA_'+a) for a in ('Attack','Parry','Roll','Move')}
    prop = p.get_editor_property
    state = p.get_current_action_state
    hp = lambda: prop('CurrentHealth')
    attack = lambda: prop('bIsAttackWindowActive')
    parry = lambda: prop('bIsParryWindowActive')
    clock = lambda: G.get_time_seconds(world)
    x = lambda: p.get_actor_location().x
    def wait(t):
        yield from wait_for(lambda: clock()>=t, 8)

    def press(action):
        value = u.Vector(0,1,0) if action=='Move' else u.Vector(1,0,0)
        inp.inject_input_vector_for_action(actions[action], value, [], [])

    def begin(action, expected):
        press(action)
        yield from wait_for(lambda: state()==expected, 0.5)
        check(action+'_started_'+str(len(result['checks'])), state()==expected)

    def hit(name, damage=10, immune=False):
        before = hp()
        dealt = G.apply_damage(p,damage,boss.get_controller(),boss,u.DamageType)
        expected = 0 if immune else damage
        result['samples'][name] = [round(clock(),3), hp(), str(state())]
        check(name+'_damage',dealt==expected and hp()==before-expected,(dealt,hp(),before))
        check(name+'_windows_closed',not attack() and not parry())
        check(name+'_reaction',state()==(S.ROLLING if immune else S.HIT_REACT),state())

    def recover(name):
        start=clock()
        press('Attack')
        yield from wait(start+0.06)
        check(name+'_locked',state()==S.HIT_REACT and not attack(),state())
        while state()==S.HIT_REACT:
            if attack() or parry() or clock()-start>3:
                raise AssertionError(name+' stale window or stuck hit reaction')
            yield
        result['samples'][name+'_recovery']=round(clock()-start,3)
        check(name+'_idle',state()==S.IDLE and not attack() and not parry())
        pos=x()
        for _ in range(6):
            press('Move')
            yield
        check(name+'_movement',x()>pos,(x(),pos))

    check('initial_hp',hp()==90)
    yield from begin('Attack',S.ATTACKING)
    yield from wait_for(attack)
    hit('active_attack')
    yield from recover('active_attack')
    yield from begin('Attack',S.ATTACKING)
    yield from wait(clock()+0.065)
    pos=x()
    hit('windup')
    yield from wait(clock()+0.1)
    check('advance_cancelled',x()<pos,(x(),pos))
    yield from recover('windup')

    yield from begin('Parry',S.PARRYING)
    start=clock()
    check('parry_open',parry())
    yield from wait_for(lambda: not parry())
    result['samples']['window']=round(clock()-start,3)
    check('window_duration',abs(clock()-start-prop('ParryWindowDuration'))<0.05)
    press('Attack')
    yield from wait(start+0.92)
    check('failed_parry_locked',state()==S.PARRYING,state())
    yield from wait_for(lambda: state()==S.IDLE)
    result['samples']['failed_parry']=round(clock()-start,3)
    check('failed_parry_duration',abs(clock()-start-1)<0.05)
    yield from begin('Parry',S.PARRYING)
    check('open_before_unblockable',parry())
    hit('unblockable')
    yield from recover('unblockable')
    yield from begin('Parry',S.PARRYING)
    yield from wait_for(lambda: not parry())
    check('miss_before_hit',state()==S.PARRYING)
    hit('missed_parry')
    yield from recover('missed_parry')

    speed=p.character_movement.max_walk_speed
    pos=x()
    yield from begin('Roll',S.ROLLING)
    start=clock()
    for name,offset in [('roll_start',0),('roll_move',0.2),('roll_recovery',0.46),('roll_end',0.52)]:
        yield from wait(start+offset)
        hit(name,100,True)
    yield from wait_for(lambda: state()==S.IDLE)
    end=clock()
    result['samples']['roll']=[round(end-start,3),round(x()-pos,2)]
    check('roll_duration',abs(end-start-prop('RollDuration'))<0.05)
    check('roll_distance',abs(x()-pos-225)<4,(x(),pos))
    check('speed_restored',p.character_movement.max_walk_speed==speed)
    hit('after_roll')
    yield from recover('after_roll')
    yield from wait(end+4.7)
    press('Roll')
    yield from wait(end+4.85)
    check('cooldown_locked',state()==S.IDLE)
    yield from wait(end+5.08)
    yield from begin('Roll',S.ROLLING)
    # Probe every observed gameplay frame of the second roll, including recovery.
    again=clock()
    count=0
    last=0
    while state()==S.ROLLING:
        last=clock()-again
        if last>1 or G.apply_damage(p,100,boss.get_controller(),boss,u.DamageType)!=0 or hp()!=40:
            raise AssertionError(f'roll interrupted at {last}s')
        count+=1
        yield
    result['samples']['continuous_roll']=[count,round(last,3)]
    check('continuous_immunity',count>1 and last>prop('RollMoveDuration') and state()==S.IDLE)
    check('cooldown_recovered',hp()==40)
    yield from begin('Attack',S.ATTACKING)
    yield from wait_for(attack)
    yield from wait_for(lambda: state()==S.IDLE)
    check('next_attack_clean',not attack() and not parry())
    # A second hit must replace the old reaction and not end on its old callback.
    hit('repeat_first')
    yield from wait(clock()+0.3)
    hit('repeat_second')
    yield from wait(clock()+0.3)
    check('repeat_still_locked',state()==S.HIT_REACT and hp()==20)
    yield from wait_for(lambda: state()==S.IDLE)
    yield from begin('Parry',S.PARRYING)
    check('repeat_parry_restored',parry())
    yield from wait_for(lambda: state()==S.IDLE)
    check('final_idle',not attack() and not parry() and hp()==20)
    result['success']=True


runner=run()
ending=None
def tick(dt):
    global ending
    if ending is not None:
        if time.monotonic()-ending>2:
            (root/'Saved/player_state.json').write_text(json.dumps(result,indent=2),encoding='utf-8')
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
