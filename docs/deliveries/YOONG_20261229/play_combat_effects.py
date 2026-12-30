"""PIE test of combat visual presentation without altering gameplay values."""
import unreal as u,time,json,pathlib,traceback
ed=u.get_editor_subsystem(u.UnrealEditorSubsystem)
le=u.get_editor_subsystem(u.LevelEditorSubsystem)
g=u.GameplayStatics
V=u.Vector
P=u.MordenGamePhase
D=u.MordenDashState
S=u.MordenActionState
out=pathlib.Path(u.Paths.project_saved_dir())/'CombatPresentation'
result=[]
def wait(s):
    end=time.monotonic()+s
    while time.monotonic()<end:yield
def until(test,limit=8):
    end=time.monotonic()+limit
    while not test():
        assert time.monotonic()<end,'timeout'
        yield
def save():(out/'combat_effects_cases.json').write_text(json.dumps(result,indent=2),encoding='utf8')
def begin():
    le.editor_request_begin_play()
    yield from until(lambda:ed.get_game_world() and g.get_player_character(ed.get_game_world(),0))
    yield from wait(.25)
    w=ed.get_game_world();m=g.get_game_mode(w);p=g.get_player_character(w,0);b=g.get_actor_of_class(w,u.MordenBossCharacter)
    m.get_editor_property('StartScreenWidget').get_editor_property('StartButton').on_clicked.broadcast()
    yield from wait(.2)
    return w,m,p,b,g.get_player_controller(w,0)
def end():
    le.editor_request_end_play()
    yield from until(lambda:not ed.get_game_world())
    yield from wait(.25)
def press(key):
    sub,=[x for x in u.ObjectIterator(u.EnhancedInputLocalPlayerSubsystem) if x.get_outer().get_name().startswith('LocalPlayer_')]
    sub.inject_input_vector_for_action(u.load_asset('/Game/ProjectMorden/Input/Actions/IA_'+key),V(1,0,0),[],[])
def asset_name(comp):
    if not comp:return ''
    a=comp.get_asset()
    return a.get_name() if a else ''
def world_effects():
    names=set()
    for comp in u.ObjectIterator(u.NiagaraComponent):
        try:
            if comp.is_active() and 'UEDPIE_0' in comp.get_path_name(): names.add(asset_name(comp))
        except Exception:pass
    return names
def case_dash():
    w,m,p,b,pc=yield from begin()
    p.set_actor_location(b.get_actor_location()+b.get_actor_forward_vector()*1000+V(0,0,-45),False,True)
    m.set_current_phase(P.COMBAT)
    b.start_dash()
    assert b.get_editor_property('CurrentDashState')==D.TELEGRAPH
    clk=lambda:g.get_time_seconds(w)
    t=clk()
    yield from until(lambda:b.get_editor_property('DashTelegraphEffect') or b.get_editor_property('CurrentDashState')!=D.TELEGRAPH,10)
    assert b.get_editor_property('DashTelegraphEffect'),('cue missing',b.get_editor_property('CurrentDashState'),clk()-t)
    cue=b.get_editor_property('DashTelegraphEffect')
    cue_at=clk()-t
    u.log('COMBAT_FX_CUE '+str((asset_name(cue),cue_at,cue.get_editor_property('relative_location').to_tuple())))
    assert asset_name(cue)=='NS_Boss_DashTelegraph_v10'
    assert abs(cue_at-2.15)<.1
    assert (cue.get_editor_property('relative_location')-V(0,0,-10)).length()<.1
    assert 'Sword' in cue.get_attach_parent().get_name()
    yield from until(lambda:b.get_editor_property('CurrentDashState')==D.WAITING)
    p.set_actor_location(p.get_actor_location()+b.get_actor_right_vector()*400,False,True)
    yield from until(lambda:b.get_editor_property('CurrentDashState')==D.DASHING)
    assert not b.get_editor_property('DashTelegraphEffect')
    trail=b.get_editor_property('DashTrailEffect')
    assert asset_name(trail)=='NS_Boss_DashTrail_v05'
    yield from until(lambda:not b.get_editor_property('DashTrailEffect'),1)
    assert b.get_editor_property('CurrentDashState')==D.DASHING
    yield from until(lambda:b.get_editor_property('CurrentDashState')==D.RECOVERY)
    assert not b.get_editor_property('DashTrailEffect') and not b.get_editor_property('DashTelegraphEffect')
    result.append(dict(case='dash_cue_trail',status='PASS',cue_time=cue_at))
    save();yield from end()
def case_parry_death():
    w,m,p,b,pc=yield from begin()
    target=b.get_actor_location()+b.get_actor_forward_vector()*219
    p.set_actor_location_and_rotation(V(target.x,target.y,99),u.Rotator(yaw=b.get_actor_rotation().yaw+180),False,True)
    p.character_movement.stop_movement_immediately()
    m.set_current_phase(P.FIRST_PARRY)
    b.start_attack()
    anim=b.mesh.get_anim_instance()
    yield from until(lambda:b.get_editor_property('bIsAttacking') and anim.montage_get_position(anim.get_current_active_montage())>.85)
    press('Parry')
    yield from until(lambda:m.get_current_phase()==P.COMBAT)
    yield from until(lambda:p.get_editor_property('ThrustReadyEffect'),1)
    assert asset_name(p.get_editor_property('ThrustReadyEffect'))=='NS_Player_ThrustReady_v04'
    assert 'NS_Player_ParrySpark_v03' in world_effects(),world_effects()
    press('Attack')
    yield from until(lambda:p.get_current_action_state()==S.ATTACKING,2)
    assert asset_name(p.get_editor_property('ThrustStreakEffect'))=='NS_Player_ThrustStreak_v03'
    assert not p.get_editor_property('ThrustReadyEffect')
    yield from until(lambda:b.get_editor_property('CurrentHealth')==270,2)
    assert 'NS_Boss_HitAsh_v07' in world_effects(),world_effects()
    yield from until(lambda:p.get_current_action_state()==S.IDLE,3)
    assert not p.get_editor_property('ThrustStreakEffect')
    assert p.get_editor_property('CurrentHealth')==90
    result.append(dict(case='parry_riposte_effects',status='PASS',hp=90,boss_hp=270))
    save()
    assert g.apply_damage(b,500,pc,p,u.DamageType)>0
    t=g.get_time_seconds(w)
    assert m.get_current_phase()==P.ENDING
    yield from until(lambda:b.get_editor_property('DeathDissolveProgress')>0,4)
    dt=g.get_time_seconds(w)-t
    assert abs(dt-2.9)<.13,dt
    assert asset_name(b.get_editor_property('DeathAshEffect'))=='NS_Cine_BossAshDissolve_v14'
    mats=[b.mesh.get_material(i) for i in range(b.mesh.get_num_materials())]
    changed=[x for x in mats if isinstance(x,u.MaterialInstanceDynamic)]
    assert len(changed)>=12,len(changed)
    cloth=[c for c in b.get_components_by_class(u.SkinnedMeshComponent) if c!=b.mesh and c.get_name().endswith('_Cloth')]
    assert len(cloth)==2 and all(all(isinstance(c.get_material(i),u.MaterialInstanceDynamic) for i in range(c.get_num_materials())) for c in cloth)
    pc.set_control_rotation(u.Rotator(pitch=-10,yaw=p.get_actor_rotation().yaw))
    yield from until(lambda:b.get_editor_property('DeathDissolveProgress')>=.45,4)
    u.SystemLibrary.execute_console_command(w,'Shot SHOWUI filename='+str(out/'boss_dissolve.png')+' -nosuffix')
    yield from until(lambda:b.get_editor_property('DeathDissolveProgress')>=1,4)
    done=g.get_time_seconds(w)-t
    assert abs(done-5.1)<.15,done
    assert not b.mesh.is_visible() and all(not c.is_visible() for c in cloth)
    assert not b.get_editor_property('DeathAshEffect')
    swords=[c for c in b.get_components_by_class(u.StaticMeshComponent) if 'Sword' in c.get_name()]
    assert len(swords)==1 and swords[0].is_visible()
    result.append(dict(case='death_dissolve',status='PASS',start=dt,done=done,body_dynamic_slots=len(changed),cloth=len(cloth)))
    save();yield from end()
def case_dust():
    w,m,p,b,pc=yield from begin()
    yield from until(lambda:not p.character_movement.is_falling())
    press('Jump')
    yield from until(lambda:p.character_movement.is_falling())
    yield from until(lambda:not p.character_movement.is_falling())
    yield from until(lambda:'NS_Player_LandDust_v04' in world_effects(),1)
    yield from until(lambda:p.get_current_action_state()==S.IDLE)
    press('Roll')
    yield from until(lambda:p.get_current_action_state()==S.ROLLING)
    yield from until(lambda:'NS_Player_RollDust_v06' in world_effects(),1)
    yield from until(lambda:p.get_current_action_state()==S.IDLE)
    assert p.get_editor_property('CurrentHealth')==90
    result.append(dict(case='roll_land_dust',status='PASS'))
    save();yield from end()
def case_ready_expiry():
    w,m,p,b,pc=yield from begin()
    target=b.get_actor_location()+b.get_actor_forward_vector()*219
    p.set_actor_location_and_rotation(V(target.x,target.y,99),u.Rotator(yaw=b.get_actor_rotation().yaw+180),False,True)
    p.character_movement.stop_movement_immediately()
    m.set_current_phase(P.FIRST_PARRY)
    b.start_attack()
    anim=b.mesh.get_anim_instance()
    yield from until(lambda:b.get_editor_property('bIsAttacking') and anim.montage_get_position(anim.get_current_active_montage())>.85)
    press('Parry')
    yield from until(lambda:p.get_editor_property('ThrustReadyEffect'))
    yield from until(lambda:not p.get_editor_property('bHasEmpoweredThrustOpportunity'),4)
    yield from until(lambda:not p.get_editor_property('ThrustReadyEffect'),1)
    assert b.get_editor_property('CurrentHealth')==300
    result.append(dict(case='ready_effect_expires',status='PASS'))
    save();yield from end()
def run():
    try:
        yield from case_dash()
        yield from case_parry_death()
        yield from case_dust()
        yield from case_ready_expiry()
        u.log('COMBAT_EFFECTS PASS')
    except Exception:
        result.append(dict(status='FAIL',error=traceback.format_exc()));save();u.log_error('COMBAT_EFFECTS FAIL '+traceback.format_exc())
        le.editor_request_end_play();yield from wait(1)
    u.unregister_slate_post_tick_callback(handle);u.SystemLibrary.quit_editor()
it=run()
def tick(dt):next(it,None)
handle=u.register_slate_post_tick_callback(tick)
