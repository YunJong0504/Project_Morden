"""Run via -ExecCmds="py <path>" with December main open in a disposable editor process.
PIE positions are controlled. Movement through the entire map and native menu events are not covered.
"""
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
 for a in [p,b]:
  log(a.get_name(),a.mesh.skeletal_mesh_asset.get_name(),a.mesh.get_anim_instance(),a.get_actor_location().to_tuple(),[(c.get_name(),str(c.get_attach_socket_name())) for c in a.get_components_by_class(u.SceneComponent) if 'Sword' in c.get_name() or 'Cloth' in c.get_name()])
 assert p.mesh.skeletal_mesh_asset.get_name()=='SK_Player'
 assert b.mesh.skeletal_mesh_asset.get_name()=='SK_Morden'
 assert m.get_current_phase()==u.MordenGamePhase.START_SCREEN
 screen=m.get_editor_property('StartScreenWidget')
 log('title',[a.get_name() for a in u.ObjectIterator(u.UserWidget) if 'WBP_Title_C_' in a.get_name()])
 screen.get_editor_property('StartButton').on_clicked.broadcast()
 yield from wait(1)
 sub,=[a for a in u.ObjectIterator(u.EnhancedInputLocalPlayerSubsystem) if a.get_outer().get_name().startswith('LocalPlayer_')]
 def press(key):sub.inject_input_vector_for_action(u.load_asset('/Game/ProjectMorden/Input/Actions/IA_'+key),V(1,0,0),[],[])
 def move(x,y,z):
  p.set_actor_location_and_rotation(V(x,y,z),u.Rotator(),False,True)
  p.character_movement.stop_movement_immediately()
 def lesson():return str(m.get_editor_property('CurrentLesson'))
 for i,point in enumerate([(-10101,-4629,1300),(-6926,-1542,750),(-6143,-4735,690),(-4718,-2629,260)]):
  if i==2:
   for _ in range(22):
    press('Crouch')
    yield
   log('crouched',p.get_editor_property('bIsCrouched'))
  move(*point)
  yield from wait(.15)
  log('lesson',lesson(),p.get_actor_location().to_tuple())
 move(-3420,0,100)
 yield from wait(.4)
 for i in range(2):
  move(-3450,0,98)
  yield from wait(.12)
  press('Attack')
  yield from wait(.52)
  log('swing',p.get_current_action_state(),[tuple(round(x) for x in c.get_world_location().to_tuple()) for c in p.get_components_by_class(u.SceneComponent) if 'Trace' in c.get_name()],lesson())
  yield from wait(1.05)
 yield from wait(.4)
 log('vines',len(g.get_all_actors_of_class(w,u.MordenTutorialVine)))
 log('vine',lesson(),p.get_actor_location().to_tuple())
 assert m.get_editor_property('CurrentLesson')==u.MordenLesson.GATE
 move(-3080,0,100)
 yield from wait(.3)
 log('gate',m.get_current_phase(),p.get_actor_location().to_tuple())
 assert m.get_current_phase()==u.MordenGamePhase.BOSS_INTRO
 start,=[a for a in g.get_all_actors_of_class(w,u.PlayerStart) if a.get_editor_property("player_start_tag")=="MordenArenaStart"]
 assert (p.get_actor_location()-start.get_actor_location()).length()<15
 yield from wait(9.5)
 deadline=time.monotonic()+10
 while time.monotonic()<deadline:
  anim=b.mesh.get_anim_instance()
  montage=anim.get_current_active_montage()
  if montage and b.get_editor_property('bIsAttacking') and anim.montage_get_position(montage)>.84:
   press('Parry')
   log('parry',anim.montage_get_position(montage))
   break
  yield
 phase=m.get_current_phase
 async_end=time.monotonic()+8
 while phase()==u.MordenGamePhase.FIRST_PARRY and time.monotonic()<async_end:yield
 log('combat',phase(),p.get_editor_property('CurrentHealth'))
 assert phase()==u.MordenGamePhase.COMBAT
 press('Attack')
 for _ in range(6):
  yield from wait(.1)
  log('thrust',p.get_current_action_state(),[tuple(round(x) for x in c.get_world_location().to_tuple()) for c in p.get_components_by_class(u.SceneComponent) if 'Trace' in c.get_name()],b.get_editor_property('CurrentHealth'))
 log('thrust_hp',b.get_editor_property('CurrentHealth'))
 assert b.get_editor_property('CurrentHealth')==270
 move(550,0,99)
 state=lambda:b.get_editor_property('CurrentDashState')
 last=None
 rolled=False
 deadline=time.monotonic()+18
 while time.monotonic()<deadline:
  if state()!=last:
   last=state()
   cloth=[c.get_asset().get_name() for c in b.get_components_by_class(u.ChaosClothComponent)]
   log('dash',last,b.get_actor_location().to_tuple(),cloth)
   assert len(cloth)==2 and all(x.endswith('_dash')==(last==u.MordenDashState.DASHING) for x in cloth)
  if state()==u.MordenDashState.TELEGRAPH and p.get_current_action_state()==u.MordenActionState.IDLE and not rolled:
   press('Roll')
   rolled=True
  if state()==u.MordenDashState.RECOVERY:break
  yield
 assert state()==u.MordenDashState.RECOVERY
 assert g.apply_damage(b,500,g.get_player_controller(w,0),p,u.DamageType)>0
 yield from wait(.4)
 log('ending',phase())
 assert phase()==u.MordenGamePhase.ENDING
 deadline=time.monotonic()+120
 while phase()!=u.MordenGamePhase.END_SCREEN:
  assert time.monotonic()<deadline,'ending timeout'
  yield
 log('end',phase())
 assert phase()==u.MordenGamePhase.END_SCREEN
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
