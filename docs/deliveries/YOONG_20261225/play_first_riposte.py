"""PIE on December main. Exercises the same input path on first and regular parries. Closes editor."""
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
def run(case):
 le.editor_request_begin_play()
 yield from until(lambda:ed.get_game_world() and g.get_player_character(ed.get_game_world(),0))
 yield from wait(.5)
 w=ed.get_game_world()
 p=g.get_player_character(w,0)
 b=g.get_actor_of_class(w,u.MordenBossCharacter)
 m=g.get_game_mode(w)
 m.get_editor_property('StartScreenWidget').get_editor_property('StartButton').on_clicked.broadcast()
 yield from wait(.5)
 sub,=[a for a in u.ObjectIterator(u.EnhancedInputLocalPlayerSubsystem) if a.get_outer().get_name().startswith('LocalPlayer_')]
 def press(key):
  sub.inject_input_vector_for_action(u.load_asset('/Game/ProjectMorden/Input/Actions/IA_'+key),V(1,0,0),[],[])
 if case=='basic':
  p.set_actor_location_and_rotation(V(500,0,99),u.Rotator(),False,True)
  p.character_movement.stop_movement_immediately()
  m.set_current_phase(P.COMBAT)
  yield from wait(.15)
  origin=p.get_actor_location()
  press('Attack')
  yield from until(lambda:p.get_current_action_state()==u.MordenActionState.ATTACKING,1)
  peak=0
  deadline=g.get_time_seconds(w)+3
  while p.get_current_action_state()==u.MordenActionState.ATTACKING:
   delta=p.get_actor_location()-origin
   peak=max(peak,(delta.x**2+delta.y**2)**.5)
   assert g.get_time_seconds(w)<deadline
   yield
  u.log('RIPOSTE basic peak cm '+str(peak))
  assert peak<1 and p.get_current_action_state()==u.MordenActionState.IDLE
  return
 target=b.get_actor_location()+b.get_actor_forward_vector()*219
 p.set_actor_location_and_rotation(V(target.x,target.y,99),u.Rotator(yaw=b.get_actor_rotation().yaw+180),False,True)
 p.character_movement.stop_movement_immediately()
 m.set_current_phase(P.COMBAT if case=='normal' else P.FIRST_PARRY)
 if case=='normal':b.start_attack()
 else:assert abs(g.get_global_time_dilation(w)-.4)<.01
 anim=b.mesh.get_anim_instance()
 yield from until(lambda:b.get_editor_property('bIsAttacking') and anim.montage_get_position(anim.get_current_active_montage())>.85)
 press('Parry')
 yield from until(lambda:b.get_editor_property('bIsParryReacting'))
 assert m.get_current_phase()==P.COMBAT and abs(g.get_global_time_dilation(w)-1)<.01
 clock=lambda:g.get_time_seconds(w)
 start=clock()
 hp=lambda:b.get_editor_property('CurrentHealth')
 attack=None
 hits=[]
 while clock()-start<1.6:
  dt=clock()-start
  if case!='no_input' and (dt==0 or (case=='repeat' and .15<dt<.8 and int(dt*10)%2==0)):press('Attack')
  if p.get_current_action_state()==u.MordenActionState.ATTACKING and attack is None:attack=dt
  if hp()!=(hits[-1] if hits else 300):hits.append(hp())
  yield
 u.log('RIPOSTE '+str((case,attack,hits,p.get_editor_property('CurrentHealth'))))
 assert p.get_editor_property('CurrentHealth')==90
 if case=='no_input':assert attack is None and not hits
 else:assert attack is not None and .4<=attack<.7 and hits==[270]
def runner():
 try:
  yield from wait(1)
  for case in ('basic','first','normal','repeat','no_input'):
   yield from run(case)
   le.editor_request_end_play()
   yield from wait(1)
  u.log('RIPOSTE PASS')
 except Exception:
  u.log_error('RIPOSTE '+traceback.format_exc())
  le.editor_request_end_play()
  yield from wait(1)
 u.unregister_slate_post_tick_callback(handle)
 u.SystemLibrary.quit_editor()
it=runner()
def tick(dt):next(it,None)
handle=u.register_slate_post_tick_callback(tick)
