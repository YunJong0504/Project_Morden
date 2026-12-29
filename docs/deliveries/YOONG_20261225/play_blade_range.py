"""PIE frontal blade test. Set distance after parry to isolate alignment. Exits editor."""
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
def run(thrust,distance):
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
 if thrust:
  target=b.get_actor_location()+b.get_actor_forward_vector()*219
  p.set_actor_location_and_rotation(V(target.x,target.y,99),u.Rotator(yaw=b.get_actor_rotation().yaw+180),False,True)
  p.character_movement.stop_movement_immediately()
  m.set_current_phase(P.COMBAT)
  b.start_attack()
  anim=b.mesh.get_anim_instance()
  yield from until(lambda:b.get_editor_property('bIsAttacking') and anim.montage_get_position(anim.get_current_active_montage())>.85)
  press('Parry')
  yield from until(lambda:b.get_editor_property('bIsParryReacting'))
  yield from wait(.4)
 else:
  b.set_actor_tick_enabled(False)
  m.set_current_phase(P.COMBAT)
 forward=b.get_actor_forward_vector()
 target=b.get_actor_location()+forward*distance
 p.set_actor_location_and_rotation(V(target.x,target.y,99),u.Rotator(yaw=b.get_actor_rotation().yaw+180),False,True)
 p.character_movement.stop_movement_immediately()
 points=p.get_components_by_class(u.SceneComponent)
 def point(key):return next(x for x in points if 'Trace'+key in x.get_name())
 root,tip=point('Start'),point('End')
 press('Attack')
 attacking=lambda:p.get_current_action_state()==u.MordenActionState.ATTACKING
 yield from until(attacking,2)
 assert p.get_editor_property('bIsCurrentAttackEmpowered')==thrust
 anim=p.mesh.get_anim_instance()
 montage=anim.get_current_active_montage()
 hp=lambda:b.get_editor_property('CurrentHealth')
 assert hp()==300
 origin=p.get_actor_location()
 span=(.25,.55) if thrust else (.47,.52)
 hits=[]
 contact=[]
 peak=0
 signed=0
 def separation():
  d=p.get_actor_location()-b.get_actor_location()
  return (d.x**2+d.y**2)**.5
 initial=separation()
 end=time.monotonic()+4
 while attacking():
  assert time.monotonic()<end
  t=round(anim.montage_get_position(montage),4)
  delta=p.get_actor_location()-origin
  movement=(delta.x**2+delta.y**2)**.5
  if movement>peak:
   peak=movement
   signed=-(delta.x*forward.x+delta.y*forward.y)
  if hp()!=(hits[-1][1] if hits else 300):hits.append((t,hp()))
  if span[0]<=t<=span[1]:
   hit=u.SystemLibrary.sphere_trace_single(w,root.get_world_location(),tip.get_world_location(),5,u.TraceTypeQuery.TRACE_TYPE_QUERY1,False,[p],u.DrawDebugTrace.NONE,True)
   if hit and b in hit.to_tuple():contact.append(t)
  yield
 u.log('BLADE '+str((thrust,distance,round(initial,1),round(peak,1),round(signed,1),contact[:1],hits,hp())))
 assert len(hits)<=1 and hp() in (300,270 if thrust else 290)
 # The player must stay still at close range and advance directly toward the boss otherwise.
 expected=min(70,max(0,initial-206)) if thrust else 0
 assert abs(peak-expected)<1 and abs(signed-expected)<1, (distance,peak,signed,expected)
 if thrust and distance<=272:assert hp()==270
 assert bool(contact)==bool(hits), (contact,hits)
 if hits:assert abs(contact[0]-hits[0][0])<.05
 return hp()
def runner():
 try:
  yield from wait(1)
  for thrust in (False,True):
   results=[]
   for distance in ([120,150,180,200,205,210,215,220,260,320] if not thrust else [120,140,180,205,206,207,210,250,270,272,273,275,276,277,280,300,320,400]):
    results.append((yield from run(thrust,distance)))
    le.editor_request_end_play()
    yield from wait(.6)
   assert 300 in results and (270 if thrust else 290) in results
  u.log('BLADE PASS')
 except Exception:
  u.log_error('BLADE '+traceback.format_exc())
  le.editor_request_end_play()
  yield from wait(1)
 u.unregister_slate_post_tick_callback(handle)
 u.SystemLibrary.quit_editor()
it=runner()
def tick(dt):next(it,None)
handle=u.register_slate_post_tick_callback(tick)
