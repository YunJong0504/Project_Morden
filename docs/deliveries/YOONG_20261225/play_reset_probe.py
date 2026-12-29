"""PIE: consecutive retry button cycles in December main. Closes editor."""
import unreal as u, time, traceback
ed=u.get_editor_subsystem(u.UnrealEditorSubsystem)
le=u.get_editor_subsystem(u.LevelEditorSubsystem)
g=u.GameplayStatics
V=u.Vector
P=u.MordenGamePhase
def wait(s):
 end=time.monotonic()+s
 while time.monotonic()<end: yield
def until(test,limit=8):
 end=time.monotonic()+limit
 while not test():
  assert time.monotonic()<end, 'timeout'
  yield
S=u.MordenActionState
D=u.MordenDashState
def log(*args):u.log('RESET '+str(args))
def bind():
 global w,m,p,b,pc,sub
 w=ed.get_game_world()
 m=g.get_game_mode(w)
 p=g.get_player_character(w,0)
 pc=g.get_player_controller(w,0)
 b=g.get_actor_of_class(w,u.MordenBossCharacter)
 sub,=[a for a in u.ObjectIterator(u.EnhancedInputLocalPlayerSubsystem) if a.get_outer().get_name().startswith('LocalPlayer_')]
def press(key):
 sub.inject_input_vector_for_action(u.load_asset('/Game/ProjectMorden/Input/Actions/IA_'+key),V(1,0,0),[],[])
def visible(cls):
 return [a for a in u.ObjectIterator(u.UserWidget) if a.get_class()==cls and a.is_in_viewport()]
def retry():return visible(m.get_editor_property('RetryScreenWidgetClass'))
def hp():return p.get_editor_property('CurrentHealth')
def bhp():return b.get_editor_property('CurrentHealth')
def state():return p.get_current_action_state()
def dash():return b.get_editor_property('CurrentDashState')
def phase():return m.get_current_phase()
def rate():return g.get_global_time_dilation(w)
def hit(n):return g.apply_damage(p,n,b.get_controller(),b,u.DamageType)
def buff():return p.get_editor_property('bHasEmpoweredThrustOpportunity')
def flags():
 return [k for k in ('bIsAttackWindowActive','bIsParryWindowActive','bIsCurrentAttackEmpowered','bHasEmpoweredThrustOpportunity') if p.get_editor_property(k)]
def restart(label,dead=True):
 if dead:
  log('death',label,hp(),state(),rate(),flags(),dash())
  assert hp()==0 and state()==S.DEAD and abs(rate()-1)<.01
  # No tick or second damage call may clear the opportunity for us.
  assert not flags()
  assert hit(30)==0
  press('Attack')
  yield from wait(.25)
  assert state()==S.DEAD and hp()==0 and not flags()
 yield from until(lambda:phase()==P.RETRY_SCREEN and retry(),12)
 yield from wait(.15)
 log('panel',label,len(retry()),rate(),hp(),pc.get_editor_property('show_mouse_cursor'),flags(),dash())
 assert not flags()
 assert len(retry())==1 and pc.get_editor_property('show_mouse_cursor') and abs(rate()-1)<.01
 assert not m.get_editor_property('GameHUDWidget')
 retry()[0].get_editor_property('RetryButton').on_clicked.broadcast()
 yield from wait(.65)
 yield from until(lambda:ed.get_game_world() and g.get_player_character(ed.get_game_world(),0) and g.get_game_mode(ed.get_game_world()).get_current_phase()==P.FIRST_PARRY,8)
 bind()
 yield from wait(.25)
 hud=m.get_editor_property('GameHUDWidget')
 log('respawn',label,phase(),hp(),bhp(),state(),flags(),dash(),rate(),p.get_actor_location().to_tuple(),b.get_actor_location().to_tuple(),hud,len(retry()))
 assert hp()==90 and bhp()==300 and state()==S.IDLE and not flags()
 assert abs(rate()-.4)<.01 and phase()==P.FIRST_PARRY
 start,=[a for a in g.get_all_actors_of_class(w,u.PlayerStart) if a.get_editor_property("player_start_tag")=="MordenArenaStart"]
 assert (p.get_actor_location()-start.get_actor_location()).length()<15 and abs(b.get_actor_location().x-1107.30)<10
 assert not retry() and hud and hud.is_in_viewport() and len(visible(hud.get_class()))==1
 assert not pc.get_editor_property('show_mouse_cursor') and not pc.is_move_input_ignored() and not pc.is_look_input_ignored()
 assert not g.is_game_paused(w) and not p.mesh.get_editor_property('pause_anims')
 assert all(not b.get_editor_property(k) for k in ('bIsDead','bIsParryReacting','bIsEmpoweredHitReacting','bIsAttackWindowActive'))
 yield from until(lambda:b.get_editor_property('bIsAttacking'),1)
 log('restored',label)
def parry():
 anim=b.mesh.get_anim_instance()
 yield from until(lambda:anim.montage_get_position(anim.get_current_active_montage())>.85)
 press('Parry')
 yield from until(buff,2)
 assert phase()==P.COMBAT and abs(rate()-1)<.01 and hp()==90
def check_ui():
 for name in ('WBP_PlayerHealth_C','WBP_KeyGuide_C'):
  items=[a for a in u.ObjectIterator(u.UserWidget) if a.get_class().get_name()==name and a.is_in_viewport() and a.is_visible()]
  log('visible',name,len(items))
  assert len(items)==1
 assert not [a for a in u.ObjectIterator(u.UserWidget) if a.get_name().startswith(('WBP_Title_C_','WBP_Death_C_')) and a.is_in_viewport() and a.is_visible()]
def extra():
 p.set_actor_location(V(720,0,99),False,True)
 m.set_current_phase(P.COMBAT)
 b.start_dash()
 yield from until(lambda:dash()==D.RECOVERY)
 assert hp()==60
 yield from until(lambda:dash()!=D.RECOVERY)
 assert state()==S.IDLE
 b.start_dash()
 assert dash()!=D.TELEGRAPH
 log('previous cooldown',dash())
 hit(60)
 yield from restart('cooldown')
 check_ui()
 yield from parry()
 press('Attack')
 yield from until(lambda:bhp()==270,2)
 yield from until(lambda:dash()==D.TELEGRAPH,8)
 assert g.get_time_seconds(w)<10
 log('new dash',g.get_time_seconds(w))
 # Bring HP to 30 during the telegraph; let the real sword trace deal the final blow.
 hit(60)
 assert hp()==30
 yield from until(lambda:dash()==D.DASHING,3)
 yield from until(lambda:state()==S.DEAD,2)
 yield from restart('sword')
 check_ui()
 yield from parry()
 log('extra PASS')
def run():
 yield from wait(1)
 le.editor_request_begin_play()
 yield from wait(2)
 bind()
 m.get_editor_property('StartScreenWidget').get_editor_property('StartButton').on_clicked.broadcast()
 yield from wait(.5)
 if '-ResetExtra' in u.SystemLibrary.get_command_line():
  yield from extra()
  return
 p.set_actor_location(V(500,0,99),False,True)
 m.set_current_phase(P.COMBAT)
 b.set_actor_tick_enabled(False)
 assert g.apply_damage(b,30,pc,p,u.DamageType)==30 and bhp()==270
 for key,expected,remaining in [('Attack',S.ATTACKING,60),('Parry',S.PARRYING,30)]:
  press(key)
  yield from until(lambda:state()==expected,1)
  assert hit(30)==30 and hp()==remaining and state()==S.HIT_REACT
  assert not flags()
  press('Roll')
  yield from wait(.05)
  assert state()==S.HIT_REACT
  yield from until(lambda:state()==S.IDLE,3)
  log('interrupted',key,hp(),bhp())
 press('Roll')
 yield from until(lambda:state()==S.ROLLING,1)
 yield from until(lambda:state()==S.IDLE,2)
 assert hit(30)==30
 yield from restart('three_hits')
 # Verify availability before the previous roll cooldown would expire in the new world.
 press('Roll')
 yield from until(lambda:state()==S.ROLLING,1)
 log('roll available',g.get_time_seconds(w))
 yield from restart('miss',False)
 yield from parry()
 log('hitstop',buff(),b.get_editor_property('bIsParryReacting'))
 hit(100)
 yield from restart('hitstop')
 yield from parry()
 press('Attack')
 yield from until(lambda:state()==S.ATTACKING and p.get_editor_property('bIsCurrentAttackEmpowered'),2)
 hit(100)
 yield from restart('thrust')
 yield from parry()
 press('Attack')
 yield from until(lambda:bhp()==270,2)
 yield from until(lambda:dash()==D.DASHING,10)
 hit(100)
 yield from restart('dash')
 yield from parry()
 press('Attack')
 yield from until(lambda:bhp()==270,2)
 assert hp()==90
 yield from until(lambda:dash()==D.TELEGRAPH,8)
 log('dash available',g.get_time_seconds(w))
 log('PASS')
def runner():
 try:yield from run()
 except Exception:u.log_error('RESET '+traceback.format_exc())
 le.editor_request_end_play()
 yield from wait(1)
 u.unregister_slate_post_tick_callback(handle)
 u.SystemLibrary.quit_editor()
it=runner()
def tick(dt):next(it,None)
handle=u.register_slate_post_tick_callback(tick)
