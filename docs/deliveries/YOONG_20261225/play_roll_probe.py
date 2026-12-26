"""PIE roll immunity and capsule sweeps on December main. Closes editor."""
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
def run(case,yaw,angle,clearance):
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
 import math
 clock=lambda:g.get_time_seconds(w)
 state=p.get_current_action_state
 S=u.MordenActionState
 hp=lambda:p.get_editor_property('CurrentHealth')
 pos=p.get_actor_location
 move=p.character_movement
 damage=lambda:g.apply_damage(p,30,b.get_controller(),b,u.DamageType)
 def put(pt,yaw):
  p.set_actor_location_and_rotation(pt,u.Rotator(yaw=yaw),False,True)
  move.stop_movement_immediately()
 def xy(v):return math.hypot(v.x,v.y)
 def direction(deg):return V(math.cos(math.radians(deg)),math.sin(math.radians(deg)),0)
 def sweep(origin,axis,length):
  put(origin,0)
  p.set_actor_location(origin+axis*length,True,True)
  p.set_actor_location(pos()+axis*12,True,True)
  return pos()
 origin=V(0,0,99)
 b.set_actor_location(V(1350,920,140),False,True)
 if case=='corner':
  origin=pos()
  edge=sweep(origin,direction(180),500)
  edge=sweep(edge,direction(270),500)
  u.log('DODGE corner '+str(edge))
 m.set_current_phase(P.COMBAT)
 b.set_actor_tick_enabled(False)
 axis=direction(yaw)
 wall=None
 if case=='wall':
  wall=sweep(origin,axis,3400)
  u.log('DODGE wall '+str((yaw,wall)))
  assert 1700<xy(wall)<3200
  put(wall-axis*clearance,yaw+angle)
 elif case=='corner':
  put(edge-axis*clearance,yaw)
 else:put(origin,yaw)
 yield from wait(.15)
 start=pos()
 speed=move.max_walk_speed
 press('Roll')
 yield from until(lambda:state()==S.ROLLING,1)
 t=clock()
 samples=[]
 while state()==S.ROLLING:
  dt=clock()-t
  assert dt<1
  if case=='steer':
   sub.inject_input_vector_for_action(u.load_asset('/Game/ProjectMorden/Input/Actions/IA_Move'),V(0,-1,0),[],[])
  assert damage()==0 and hp()==90
  samples.append((dt,pos()))
  yield
 elapsed=clock()-t
 end=pos()
 delta=end-start
 lastmove=max([d for d,pt in samples if xy(pt-end)>.5] or [0])
 assert state()==S.IDLE and abs(move.max_walk_speed-speed)<.01
 assert abs(elapsed-.67)<.04 and samples[-1][0]>.62
 assert max(abs(pt.z-start.z) for _,pt in samples)<12
 assert damage()==30 and hp()==60 and state()==S.HIT_REACT
 if wall:
  # Sweep the same capsule from the arena center along the final radial direction.
  boundary=sweep(origin,V(end.x/xy(end),end.y/xy(end),0),3400)
  margin=xy(boundary)-xy(end)
 elif case=='corner':
  # Rounded tutorial walls allow sliding beyond either axis of the initial contact.
  # Replay the recorded path with swept capsule moves and check every endpoint.
  put(start,yaw)
  errors=[]
  for _,pt in samples+[(elapsed,end)]:
   p.set_actor_location(pt,True,True)
   errors.append(xy(pt-pos()))
  margin=-max(errors)
  u.log('DODGE corner delta '+str(end-edge))
 else:margin=None
 row=(case,yaw,angle,clearance,round(elapsed,4),len(samples),round(samples[-1][0],4),round(lastmove,4),round(xy(delta),2),round(margin,2) if margin is not None else None,hp())
 u.log('DODGE '+str(row))
 if margin is not None:
  assert margin>=-2 and xy(delta)<223
  if wall and angle==0:assert abs(xy(delta)-clearance)<4
 else:
  assert abs(xy(delta)-225)<3 and abs(delta.y)<1 and delta.x>0
  assert abs(lastmove-.4)<.04
 if case=='cooldown':
  yield from until(lambda:clock()-t-elapsed>=4.88)
  press('Roll')
  yield from wait(.05)
  assert state()==S.IDLE
  yield from until(lambda:clock()-t-elapsed>=5.02)
  press('Roll')
  yield from until(lambda:state()==S.ROLLING,1)
  u.log('DODGE reuse '+str(clock()-t-elapsed))
def runner():
 try:
  yield from wait(1)
  cases=[('cooldown',0,0,0),('steer',0,0,0)]
  cases+=[('wall',a,0,85) for a in (0,45,90,135,180,225,270,315)]
  cases+=[('wall',90,a,c) for a,c in ((0,1),(0,180),(30,60),(-30,60),(60,60),(-60,60))]
  cases+=[('corner',225,0,120),('corner',210,0,100),('corner',240,0,90)]
  for case in cases:
   yield from run(*case)
   le.editor_request_end_play()
   yield from wait(.4)
  u.log('DODGE PASS')
 except Exception:
  u.log_error('DODGE '+traceback.format_exc())
  le.editor_request_end_play()
  yield from wait(1)
 u.unregister_slate_post_tick_callback(handle)
 u.SystemLibrary.quit_editor()
it=runner()
def tick(dt):next(it,None)
handle=u.register_slate_post_tick_callback(tick)
