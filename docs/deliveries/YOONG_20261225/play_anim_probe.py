"""PIE animation probe with simulated interruptions. Use -BossDeath for the alternate ending. Exits editor."""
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
def run():
 le.editor_request_begin_play()
 yield from until(lambda:ed.get_game_world() and g.get_player_character(ed.get_game_world(),0))
 yield from wait(.5)
 w=ed.get_game_world()
 p=g.get_player_character(w,0)
 b=g.get_actor_of_class(w,u.MordenBossCharacter)
 m=g.get_game_mode(w)
 assert m.get_current_phase()==P.START_SCREEN and m.get_editor_property('StartScreenWidget').is_in_viewport()
 m.get_editor_property('StartScreenWidget').get_editor_property('StartButton').on_clicked.broadcast()
 yield from wait(.5)
 sub,=[a for a in u.ObjectIterator(u.EnhancedInputLocalPlayerSubsystem) if a.get_outer().get_name().startswith('LocalPlayer_')]
 def press(key):
  sub.inject_input_vector_for_action(u.load_asset('/Game/ProjectMorden/Input/Actions/IA_'+key),V(1,0,0),[],[])
 S=u.MordenActionState
 pc=g.get_player_controller(w,0)
 pos=p.get_actor_location
 state=p.get_current_action_state
 phase=m.get_current_phase
 hp=lambda:p.get_editor_property('CurrentHealth')
 clock=lambda:g.get_time_seconds(w)
 def clip(actor):
  cur=actor.mesh.get_anim_instance().get_current_active_montage()
  return cur.get_name() if cur else '-'
 def sample(label):
  feet=[round(p.mesh.get_socket_location(k).z-pos().z,1) for k in ('foot_l','foot_r')]
  u.log('ANIM '+str((round(clock(),2),label,clip(p),clip(b),str(state()),p.character_movement.is_falling(),*feet,hp(),round(p.mesh.get_editor_property('relative_location').z,2),round(pos().z,2))))
 u.log('ANIM '+str(tuple((a.mesh.skeletal_mesh_asset.get_name(),a.mesh.get_anim_instance().get_class().get_name()) for a in (p,b))))
 sample('idle')
 # Compare standing mesh Z with the initial idle separately from jump recovery.
 idle=clip(p)
 mesh_z=lambda:p.mesh.get_editor_property('relative_location').z
 standing_z=mesh_z()
 initial_z=pos().z
 baseline=[p.mesh.get_socket_location(k).z-pos().z for k in ('foot_l','foot_r')]
 def check_height():
  assert abs(mesh_z()-standing_z)<.1, (standing_z,mesh_z())
  assert all(abs(p.mesh.get_socket_location(k).z-pos().z-z)<1 for k,z in zip(('foot_l','foot_r'),baseline))
 for i in range(3):
  end=clock()+.4
  while clock()<end:
   press('Crouch')
   yield
  assert clip(p)!=idle
  yield from until(lambda:clip(p)==idle,2)
  yield from wait(.4)
  sample('stand_'+str(i+1))
  check_height()
  assert abs(pos().z-initial_z)<.1
 move=u.load_asset('/Game/ProjectMorden/Input/Actions/IA_Move')
 for low,moving in ((False,True),(True,False),(True,True)):
  end=clock()+.35
  while clock()<end:
   if low:press('Crouch')
   if moving:sub.inject_input_vector_for_action(move,V(0,1,0),[],[])
   yield
  sample('low_walk' if low and moving else 'crouch' if low else 'walk')
  assert clip(p) not in (idle,'-')
 yield from until(lambda:clip(p)==idle,2)
 yield from wait(.6)
 sample('stand')
 check_height()
 for delay in (None,.12,.34,.55,'stop'):
  press('Jump')
  yield from until(lambda:p.character_movement.is_falling(),1)
  yield from wait(.4 if delay=='stop' else delay or .35)
  assert p.character_movement.is_falling()
  sample('air_'+str(delay))
  if delay=='stop':
   ai=p.mesh.get_anim_instance()
   ai.montage_stop(.05,ai.get_current_active_montage())
  elif delay:
   g.apply_damage(p,1,b.get_controller(),b,u.DamageType)
   assert state()==S.HIT_REACT
   sample('hit')
  yield from until(lambda:not p.character_movement.is_falling())
  sample('touch')
  yield from until(lambda:state()==S.IDLE,3)
  sample('free')
  yield from until(lambda:clip(p)==idle,2)
  yield from wait(.25)
  sample('ground')
  check_height()
 for key in ('Attack','Roll','Parry'):
  press(key)
  yield from wait(.15)
  sample(key)
  assert state()!=S.IDLE and clip(p) not in (idle,'-')
  yield from until(lambda:state()==S.IDLE and clip(p)==idle,3)
  sample('return')
 target=b.get_actor_location()+b.get_actor_forward_vector()*219
 p.set_actor_location_and_rotation(V(target.x,target.y,99),u.Rotator(yaw=b.get_actor_rotation().yaw+180),False,True)
 p.character_movement.stop_movement_immediately()
 m.set_current_phase(P.FIRST_PARRY)
 anim=b.mesh.get_anim_instance()
 yield from until(lambda:b.get_editor_property('bIsAttacking') and anim.montage_get_position(anim.get_current_active_montage())>.85)
 sample('slam')
 press('Parry')
 yield from until(lambda:phase()==P.COMBAT)
 sample('parried')
 press('Attack')
 yield from until(lambda:state()==S.ATTACKING,2)
 sample('thrust')
 yield from until(lambda:b.get_editor_property('CurrentHealth')==270,2)
 sample('boss_hit')
 D=u.MordenDashState
 dash=lambda:b.get_editor_property('CurrentDashState')
 yield from until(lambda:dash()==D.TELEGRAPH,10)
 last=None
 start=clock()
 while dash() in (D.TELEGRAPH,D.WAITING,D.DASHING,D.RECOVERY) or clock()-start<3:
  assert clock()-start<12
  now=(dash(),clip(b),clip(p))
  if last!=now:sample(str(dash()))
  last=now
  yield
 sample('after_dash')
 yield from until(lambda:state()==S.IDLE,3)
 if '-BossDeath' in u.SystemLibrary.get_command_line():
  g.apply_damage(b,300,pc,p,u.DamageType)
  yield from until(lambda:phase()==P.ENDING,2)
  yield from wait(.3)
  death=clip(b)
  sample('boss_death')
  assert death not in ('-',last[1])
  yield from wait(4.5)
  sample('boss_hold')
  assert clip(b)==death
  sample('PASS')
  return
 g.apply_damage(p,90,b.get_controller(),b,u.DamageType)
 yield from wait(.4)
 assert state()==S.DEAD and clip(p) not in (idle,'-')
 sample('death')
 sample('PASS')

def runner():
 try:yield from run()
 except Exception:u.log_error('ANIM '+traceback.format_exc())
 le.editor_request_end_play()
 yield from wait(1)
 u.unregister_slate_post_tick_callback(handle)
 u.SystemLibrary.quit_editor()
it=runner()
def tick(dt):next(it,None)
handle=u.register_slate_post_tick_callback(tick)
