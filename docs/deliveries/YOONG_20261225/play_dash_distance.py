"""Measure the current dash trajectory at several frame caps on the main arena."""
import csv, pathlib, time, traceback
import unreal as u

editor=u.get_editor_subsystem(u.UnrealEditorSubsystem)
level=u.get_editor_subsystem(u.LevelEditorSubsystem)
g=u.GameplayStatics
D=u.MordenDashState
V=u.Vector

def wait(seconds):
 end=time.monotonic()+seconds
 while time.monotonic()<end:
  yield

def until(test,timeout=8):
 end=time.monotonic()+timeout
 while not test():
  assert time.monotonic()<end,'timeout'
  yield

def trial(cap,repeat,blocked=False,contact=False):
 level.editor_request_begin_play()
 yield from until(lambda:editor.get_game_world() and g.get_player_character(editor.get_game_world(),0))
 yield from wait(.4)
 w=editor.get_game_world()
 p=g.get_player_character(w,0)
 b=g.get_actor_of_class(w,u.MordenBossCharacter)
 gm=g.get_game_mode(w)
 u.SystemLibrary.execute_console_command(w,'t.MaxFPS '+str(cap))
 gm.get_editor_property('StartScreenWidget').get_editor_property('StartButton').on_clicked.broadcast()
 yield from wait(.3)
 z=b.get_actor_location().z
 # Move test actors to a clear arena axis before the dash, preserving the real collision and movement.
 if blocked:
  b.set_actor_location(V(-500,0,z),False,True)
  b.set_actor_location(V(-3000,0,z),True,True)
  wall_x=b.get_actor_location().x
  assert -2600<wall_x<-1700
  bx=wall_x+450
  b.set_actor_location(V(bx,0,z),False,True)
  p.set_actor_location(V(bx-280,0,99),False,True)
 elif contact:
  start_pos=b.get_actor_location()
  front=b.get_actor_forward_vector()
  p.set_actor_location_and_rotation(start_pos+front*1100+V(0,0,99-start_pos.z),u.Rotator(yaw=b.get_actor_rotation().yaw+180),False,True)
 else:
  bx=600
  b.set_actor_location(V(bx,0,z),False,True)
  p.set_actor_location(V(-1500,0,99),False,True)
 if not contact:b.set_actor_rotation(u.Rotator(yaw=180),False)
 b.character_movement.stop_movement_immediately()
 p.character_movement.stop_movement_immediately()
 gm.set_current_phase(u.MordenGamePhase.COMBAT)
 b.start_dash()
 state=lambda:b.get_editor_property('CurrentDashState')
 clock=lambda:g.get_time_seconds(w)
 yield from until(lambda:state()==D.WAITING)
 start=b.get_actor_location()
 direction=b.get_editor_property('DashDirection')
 if blocked:
  p.set_actor_location(V(0,0,99),False,True)
 if contact:
  p.set_actor_location(start+direction*1100+V(0,0,99-start.z),False,True)
 yield from until(lambda:state()==D.DASHING)
 t=clock()
 stamps=[t]
 while state()==D.DASHING:
  assert clock()-t<3
  yield
  stamps.append(clock())
 assert state()==D.RECOVERY
 end=b.get_actor_location()
 delta=end-start
 projected=delta.x*direction.x+delta.y*direction.y
 lateral=abs(delta.x*direction.y-delta.y*direction.x)
 recovery_start=clock()
 yield from until(lambda:state()!=D.RECOVERY,3)
 rest=b.get_actor_location()-end
 row=dict(cap=cap,repeat=repeat,blocked=blocked,contact=contact,frame_rate=round((len(stamps)-1)/(stamps[-1]-stamps[0]),2),distance_cm=round(projected,3),lateral_cm=round(lateral,3),vertical_cm=round(delta.z,3),duration_s=round(recovery_start-t,4),recovery_s=round(clock()-recovery_start,4),recovery_drift_cm=round((rest.x**2+rest.y**2)**.5,3),player_hp=p.get_editor_property('CurrentHealth'))
 assert row['player_hp']==(60 if contact else 90)
 assert row['lateral_cm']<3 and row['recovery_drift_cm']<3
 if not blocked:
  assert abs(projected-920)<1
 if blocked:
  assert end.x>=wall_x-10 and projected<500
 u.log('DASH_METRIC '+str(row))
 return row

def run():
 rows=[]
 try:
  contact = '-DashContact' in u.SystemLibrary.get_command_line()
  for cap in (30,60,120,144):
   for repeat in range(2):
    rows.append((yield from trial(cap,repeat+1,contact=contact)))
    level.editor_request_end_play()
    yield from wait(.3)
  if not contact:
   rows.append((yield from trial(60,1,blocked=True)))
   level.editor_request_end_play()
   yield from wait(.3)
  dest=pathlib.Path(u.Paths.project_saved_dir())/'sword_angle'/('dash_contact.csv' if contact else 'dash_distance.csv')
  dest.parent.mkdir(parents=True,exist_ok=True)
  with dest.open('w',newline='',encoding='utf8') as f:
   writer=csv.DictWriter(f,fieldnames=rows[0].keys())
   writer.writeheader()
   writer.writerows(rows)
  u.log('DASH_METRIC PASS')
 except Exception:
  u.log_error('DASH_METRIC '+traceback.format_exc())
  level.editor_request_end_play()
  yield from wait(.5)
 u.unregister_slate_post_tick_callback(handle)
 u.SystemLibrary.quit_editor()

it=run()
def tick(dt):
 next(it,None)
handle=u.register_slate_post_tick_callback(tick)
