"""PIE regression on L_Morden_Main_20261225. This script exits the editor."""
import unreal as u, time, traceback
ed=u.get_editor_subsystem(u.UnrealEditorSubsystem)
le=u.get_editor_subsystem(u.LevelEditorSubsystem)
g=u.GameplayStatics
V=u.Vector
def log(*v): u.log('ROCK '+str(v))
def wait(s):
 t=time.monotonic()
 while time.monotonic()-t<s: yield
def run():
 yield from wait(1)
 le.editor_request_begin_play()
 yield from wait(3)
 w=ed.get_game_world()
 p=g.get_player_character(w,0)
 m=g.get_game_mode(w)
 m.get_editor_property('StartScreenWidget').get_editor_property('StartButton').on_clicked.broadcast()
 yield from wait(.5)
 cls=u.load_asset('/Game/ProjectMorden/YOONG/Tutorial/Boulder_v01/BP_Tut_FallingBoulder').generated_class()
 rocks=lambda: sorted(g.get_all_actors_of_class(w,cls),key=lambda a:a.get_actor_location().y)
 assert len(rocks())==3
 triggers=g.get_all_actors_of_class(w,u.MordenTutorialRockfall)
 radii=[actor.get_component_by_class(u.SphereComponent).get_scaled_sphere_radius() for actor in triggers]
 log("trigger radii",radii)
 assert len(radii)==3 and all(abs(r-500)<.01 for r in radii)
 clock=lambda:g.get_time_seconds(w)
 for i,a in enumerate(rocks()):
  mesh=a.get_component_by_class(u.StaticMeshComponent)
  start=mesh.get_world_location()
  tx=V(start.x,start.y,start.z-305)
  p.character_movement.stop_movement_immediately()
  t=clock()
  p.set_actor_location(tx,False,True)
  samples=[]
  rolled=False
  while a in rocks() and clock()-t<2.5:
   if i==2 and not rolled and clock()-t>1.36:
    sub,=[a for a in u.ObjectIterator(u.EnhancedInputLocalPlayerSubsystem) if a.get_outer().get_name().startswith('LocalPlayer_')]
    sub.inject_input_vector_for_action(u.load_asset('/Game/ProjectMorden/Input/Actions/IA_Roll'),V(1,0,0),[],[])
    rolled=True
   samples.append((clock()-t,mesh.get_world_location().z))
   yield
  elapsed=clock()-t
  log(i+1,elapsed,[(round(dt,2),round(z,1)) for dt,z in samples[::max(1,len(samples)//6)]],samples[-1],len(rocks()),p.get_current_action_state(),p.get_editor_property('CurrentHealth'))
  assert len(rocks())==2-i and abs(elapsed-1.5)<.12
  assert start.z-samples[-1][1]>180 and all(b[1]<=a0[1]+.01 for a0,b in zip(samples,samples[1:]))
  expected=u.MordenActionState.ROLLING if rolled else u.MordenActionState.HIT_REACT
  assert p.get_current_action_state()==expected
  if rolled:
   assert (p.get_actor_location()-tx).length()<150
  assert p.get_editor_property('CurrentHealth')==90
  p.set_actor_location(V(-10150,-6104,1300),False,True)
  yield from wait(1.8)
  p.set_actor_location(tx,False,True)
  yield from wait(1.7)
  assert len(rocks())==2-i and p.get_current_action_state()==u.MordenActionState.IDLE
  p.set_actor_location(V(-10150,-6104,1300),False,True)
  yield from wait(.2)
 log('PASS')
def runner():
 try:yield from run()
 except Exception:log(traceback.format_exc())
 le.editor_request_end_play()
 yield from wait(2)
 u.unregister_slate_post_tick_callback(handle)
 u.SystemLibrary.quit_editor()
it=runner()
def tick(dt):next(it,None)
handle=u.register_slate_post_tick_callback(tick)
