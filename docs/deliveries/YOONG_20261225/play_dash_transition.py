"""PIE regression on L_Morden_Main_20261225. Exits the editor when done."""
import unreal as u, time, traceback
ed=u.get_editor_subsystem(u.UnrealEditorSubsystem)
le=u.get_editor_subsystem(u.LevelEditorSubsystem)
g=u.GameplayStatics
V=u.Vector
def log(*v):u.log('DEC '+str(v))
def wait(s):
 t=time.monotonic()
 while time.monotonic()-t<s:yield
def run():
 yield from wait(1)
 le.editor_request_begin_play()
 yield from wait(3)
 w=ed.get_game_world()
 p=g.get_player_character(w,0)
 b=g.get_actor_of_class(w,u.MordenBossCharacter)
 m=g.get_game_mode(w)
 screen=m.get_editor_property('StartScreenWidget')
 screen.get_editor_property('StartButton').on_clicked.broadcast()
 yield from wait(.5)
 p.set_actor_location(V(720,0,95),False,True)
 m.set_current_phase(u.MordenGamePhase.COMBAT)
 tip=next(c for c in b.get_components_by_class(u.SceneComponent) if c.get_name()=='SwordTraceEnd')
 D=u.MordenDashState
 clock=lambda:g.get_time_seconds(w)
 state=lambda:b.get_editor_property('CurrentDashState')
 for trial in range(2):
  started=clock()
  while state()!=D.DASHING:
   assert clock()-started<20
   if trial and state()==D.TELEGRAPH:
    p.set_actor_location(b.get_actor_location()+V(-1130,0,-42),False,True)
   yield
  t=clock()
  hp=p.get_editor_property('CurrentHealth')
  heights=[]
  recovery=None
  while state() in (D.DASHING,D.RECOVERY):
   dt=clock()-t
   assert dt<3 and not b.get_editor_property('bIsAttacking')
   if state()==D.RECOVERY and recovery is None:recovery=dt
   if 1.05<=dt<=1.65:heights.append(tip.get_world_location().z)
   yield
  damage=hp-p.get_editor_property('CurrentHealth')
  log('check',trial+1,recovery,clock()-t-recovery,len(heights),min(heights),max(heights),damage)
  assert len(heights)>=3 and max(heights)<30
  assert abs(recovery-1.283)<.06 and abs(clock()-t-recovery-1.2)<.06
  assert damage==30
  if not trial:
   p.set_actor_location(V(-1650,0,95),False,True)
   b.set_actor_location(V(1850,0,137),False,True)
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
