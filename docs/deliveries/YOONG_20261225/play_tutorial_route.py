"""PIE input-only tutorial route. Add -FullRun to play through victory. Exits editor."""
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
 editor_boss,=[a for a in u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors() if isinstance(a,u.MordenBossCharacter)]
 editor_sword,=[c for c in editor_boss.get_components_by_class(u.StaticMeshComponent) if 'Sword' in c.get_name()]
 saved_rotation=editor_sword.get_editor_property('relative_rotation')
 le.editor_request_begin_play()
 yield from until(lambda:ed.get_game_world() and g.get_player_character(ed.get_game_world(),0))
 yield from wait(.5)
 w=ed.get_game_world()
 p=g.get_player_character(w,0)
 b=g.get_actor_of_class(w,u.MordenBossCharacter)
 m=g.get_game_mode(w)
 # The editor defaults and runtime presentation must use the same latest models.
 for actor,body,sword,names in ((p,'SK_Player','SM_PlayerSword',{'Cape_Cloth'}),(b,'SK_Morden','SM_MordenSword',{'Cloak_Cloth','Tabard_Cloth'})):
  mesh=actor.mesh
  assert mesh.get_editor_property('skeletal_mesh_asset').get_name()==body
  weapons=[c for c in actor.get_components_by_class(u.StaticMeshComponent) if 'Sword' in c.get_name()]
  assert len(weapons)==1 and weapons[0].get_editor_property('static_mesh').get_name()==sword
  cloth=[c for c in actor.get_components_by_class(u.SkinnedMeshComponent) if c!=mesh and c.get_name().endswith('_Cloth')]
  assert len(cloth)==len(names) and {c.get_name() for c in cloth}==names
  assert all(c.get_editor_property('leader_pose_component')==mesh for c in cloth)
  u.log('PREVIEW_RUNTIME '+body+' '+str(sorted(names)))
  if actor==b:
   live_rotation=weapons[0].get_editor_property('relative_rotation')
   assert all(abs((getattr(live_rotation,k)-getattr(saved_rotation,k)+180)%360-180)<.01 for k in ('roll','pitch','yaw'))
   u.log('SWORD_ROTATION '+str((live_rotation.roll,live_rotation.pitch,live_rotation.yaw)))
 assert m.get_current_phase()==P.START_SCREEN and m.get_editor_property('StartScreenWidget').is_in_viewport()
 m.get_editor_property('StartScreenWidget').get_editor_property('StartButton').on_clicked.broadcast()
 yield from wait(.5)
 sub,=[a for a in u.ObjectIterator(u.EnhancedInputLocalPlayerSubsystem) if a.get_outer().get_name().startswith('LocalPlayer_')]
 def press(key):
  sub.inject_input_vector_for_action(u.load_asset('/Game/ProjectMorden/Input/Actions/IA_'+key),V(1,0,0),[],[])
 import math
 L=u.MordenLesson
 S=u.MordenActionState
 pc=g.get_player_controller(w,0)
 pos=p.get_actor_location
 state=p.get_current_action_state
 lesson=lambda:m.get_editor_property('CurrentLesson')
 phase=m.get_current_phase
 hp=lambda:p.get_editor_property('CurrentHealth')
 clock=lambda:g.get_time_seconds(w)
 def log(*args):u.log('ROUTE '+str((round(clock(),2),tuple(round(i) for i in pos().to_tuple()),*args)))
 def ui(index):
  guides=[v for v in u.ObjectIterator(u.UserWidget) if v.get_name().startswith('WBP_KeyGuide_C_') and v.is_in_viewport() and v.is_visible()]
  if index<0:
   assert not guides
   return
  guide,=guides
  switch,=[c for c in u.ObjectIterator(u.WidgetSwitcher) if guide.get_path_name() in c.get_path_name() and c.get_name()=='Switcher']
  assert switch.get_active_widget_index()==index
 def check(stage,index):
  log('stage',lesson(),index,hp())
  assert phase()==P.TUTORIAL and lesson()==stage and hp()==90
  ui(index)
 def steer(dx,dy):
  rel=math.atan2(dy,dx)-math.radians(pc.get_control_rotation().yaw)
  sub.inject_input_vector_for_action(move,V(math.sin(rel),math.cos(rel),0),[],[])
 move=u.load_asset('/Game/ProjectMorden/Input/Actions/IA_Move')
 hurt=[]
 def walk(x,y,r=45,low=False):
  deadline=clock()+math.hypot(x-pos().x,y-pos().y)/(120 if low else 250)+2
  while math.hypot(x-pos().x,y-pos().y)>r:
   if clock()>deadline:
    log('blocked',x,y,state(),lesson(),p.get_actor_rotation().yaw)
    raise AssertionError('route')
   if state()==S.HIT_REACT and not hurt:log('rock_hit',hp());hurt.append(clock())
   if low:press('Crouch')
   steer(x-pos().x,y-pos().y)
   yield
  log('waypoint',x,y)
 log('start',pc.get_control_rotation().yaw)
 check(L.MOVE,0)
 skip='-TutorialSkip' in u.SystemLibrary.get_command_line()
 yield from walk(-10019,-5310)
 if skip:
  press('Roll')
  yield from until(lambda:state()==S.ROLLING,1)
  yield from until(lambda:state()==S.IDLE,1)
  log('early_roll',lesson())
  check(L.MOVE,0)
 yield from walk(-10180,-4470)
 check(L.JUMP,1)
 for x,y in [(-10360,-3860),(-10100,-2280),(-9650,-1550),(-9070,-1090),(-8350,-970),(-7840,-1010),(-7300,-1225)]:
  yield from walk(x,y)
 if skip:
  deadline=clock()+2
  while pos().x<-7000 and clock()<deadline:
   steer(-6800-pos().x,-1720-pos().y)
   yield
  log('walk_only',lesson(),pos().x<-7000)
 if not skip or pos().x<-7000:
  press('Jump')
  yield from walk(-7220,-1285,24) if not skip else wait(.2)
  log('jump',p.character_movement.is_falling())
  assert p.character_movement.is_falling()
 yield from walk(-6780,-1760)
 check(L.CROUCH,2)
 for point in [(-6540,-2250),(-6380,-2900),(-6265,-4010)]:
  yield from walk(*point)
 if skip:
  deadline=clock()+2.1
  while clock()<deadline and pos().y>-4610:
   steer(.21,-.978)
   yield
  log('standing',lesson())
  check(L.CROUCH,2)
 yield from walk(-6185,-4580,25,True)
 assert p.get_editor_property('bIsCrouched')
 yield from walk(-6070,-4870)
 check(L.ROLL,3)
 for point in [(-5690,-5340),(-5310,-5300),(-4950,-4830)]:
  yield from walk(*point)
 cls=u.load_asset('/Game/ProjectMorden/Tutorial/Boulder_v01/BP_Tut_FallingBoulder').generated_class()
 rocks=lambda:len(g.get_all_actors_of_class(w,cls))
 log('rocks',rocks())
 assert rocks()==3
 yield from walk(-4930,-4300)
 if not skip:
  press('Roll')
  yield from until(lambda:state()==S.ROLLING,1)
  yield from until(lambda:state()==S.IDLE,1)
  log('rolled',rocks(),hp())
  check(L.ROLL,3)
 yield from walk(-4700,-3510)
 yield from walk(-4800,-2860)
 yield from walk(-4710,-2410)
 if skip:
  yield from wait(.2)
  check(L.ROLL,3)
  log('exit_waiting',rocks(),len(hurt))
  press('Attack')
  yield from until(lambda:state()==S.ATTACKING,1)
  press('Roll')
  yield from until(lambda:state()==S.IDLE,3)
  check(L.ROLL,3)
  log('blocked_roll_ignored',lesson())
  press('Roll')
  yield from until(lambda:state()==S.ROLLING,1)
  yield from until(lambda:state()==S.IDLE,1)
  log('late_roll',lesson())
 check(L.ATTACK,4)
 yield from walk(-4650,-1400)
 yield from walk(-4480,-410)
 yield from walk(-4080,0)
 yield from walk(-3450,0,22)
 yield from wait(.3)
 press('Attack')
 yield from until(lambda:state()==S.ATTACKING,1)
 pts=[c for c in p.get_components_by_class(u.SceneComponent) if 'Trace' in c.get_name()]
 far=[]
 started=clock()
 while state()==S.ATTACKING:
  assert clock()-started<3
  anim=p.mesh.get_anim_instance()
  if .47<=anim.montage_get_position(anim.get_current_active_montage())<=.52:
   far.extend(c.get_world_location().x for c in pts)
  yield
 vine,=g.get_all_actors_of_class(w,u.MordenTutorialVine)
 center,ext=vine.get_actor_bounds(True)
 log('far_swing',max(far),center.x-ext.x)
 assert max(far)+5<center.x-ext.x
 check(L.ATTACK,4)
 yield from walk(-3390,0,16)
 yield from wait(.3)
 log('vine',rocks(),p.get_actor_rotation().yaw)
 assert rocks()==0
 for i in range(2):
  press('Attack')
  yield from until(lambda:state()==S.ATTACKING,1)
  samples=[]
  pts=[c for c in p.get_components_by_class(u.SceneComponent) if 'Trace' in c.get_name()]
  anim=p.mesh.get_anim_instance()
  started=clock()
  while state()==S.ATTACKING:
   assert clock()-started<3
   t=anim.montage_get_position(anim.get_current_active_montage())
   if .47<=t<=.52:samples.extend(c.get_world_location().x for c in pts)
   yield
  log('blade_x',max(samples))
  yield from wait(.15)
  log('swing',i+1,lesson())
  if not i:
   check(L.ATTACK,4)
   assert vine in g.get_all_actors_of_class(w,u.MordenTutorialVine)
 check(L.GATE,-1)
 assert m.get_editor_property('TutorialGuide').is_visible()
 yield from until(lambda:not g.get_all_actors_of_class(w,u.MordenTutorialVine),2)
 deadline=clock()+3
 while phase()==P.TUTORIAL:
  assert clock()<deadline
  steer(1,0)
  yield
 log('intro',phase())
 start,=[a for a in g.get_all_actors_of_class(w,u.PlayerStart) if a.get_editor_property('player_start_tag')=='MordenArenaStart']
 assert phase()==P.BOSS_INTRO and (pos()-start.get_actor_location()).length()<15
 intro_begin=time.monotonic()
 sequence=next((a for a in g.get_all_actors_of_class(w,u.LevelSequenceActor) if a.get_sequence() and a.get_sequence().get_name()=='LS_Entry_v23'),None)
 assert sequence and p.get_editor_property('hidden') and b.get_editor_property('hidden')
 assert pc.is_move_input_ignored() and pc.is_look_input_ignored()
 before_intro=pos()
 press('Attack')
 press('Parry')
 press('Roll')
 steer(1,0)
 yield from wait(.2)
 assert phase()==P.BOSS_INTRO and state()==S.IDLE and (pos()-before_intro).length()<1
 assert not b.get_editor_property('bIsAttacking')
 yield from until(lambda:phase()==P.FIRST_PARRY,15)
 intro_elapsed=time.monotonic()-intro_begin
 log('intro_finished',round(intro_elapsed,3),p.get_editor_property('hidden'),b.get_editor_property('hidden'),pc.get_view_target().get_name())
 assert 9.5<intro_elapsed<12.5 and not p.get_editor_property('hidden') and not b.get_editor_property('hidden')
 assert not next((a for a in g.get_all_actors_of_class(w,u.LevelSequenceActor) if a.get_sequence() and a.get_sequence().get_name()=='LS_Entry_v23'),None)
 assert not pc.is_move_input_ignored() and not pc.is_look_input_ignored()
 yield from wait(.22)
 log('first_parry',phase(),g.get_global_time_dilation(w))
 ui(5)
 assert abs(g.get_global_time_dilation(w)-.4)<.01
 anim=b.mesh.get_anim_instance()
 yield from until(lambda:b.get_editor_property('bIsAttacking') and anim.montage_get_position(anim.get_current_active_montage())>.85)
 press('Parry')
 yield from until(lambda:phase()==P.COMBAT,2)
 assert hp()==90 and p.get_editor_property('bHasEmpoweredThrustOpportunity')
 press('Attack')
 yield from until(lambda:b.get_editor_property('CurrentHealth')==270,2)
 assert abs(g.get_global_time_dilation(w)-1)<.01
 ui(-1)
 if '-FullRun' in u.SystemLibrary.get_command_line():
  boss_hp=lambda:b.get_editor_property('CurrentHealth')
  previous=300
  dash_start=None
  queued=True
  deadline=time.monotonic()+160
  while True:
   if boss_hp()!=previous:
    log('counter',hp(),boss_hp())
    assert previous-boss_hp()==30
    previous=boss_hp()
    if previous==0:break
   assert hp()>0 and phase()==P.COMBAT and time.monotonic()<deadline
   if b.get_editor_property('CurrentDashState')==u.MordenDashState.DASHING:
    if dash_start is None:
     dash_start=clock()
     rolled=False
    if not rolled and clock()-dash_start>=.62 and state()==S.IDLE:
     press('Roll')
     log('roll',hp())
     rolled=True
   else:
    dash_start=None
   opportunity=p.get_editor_property('bHasEmpoweredThrustOpportunity')
   if opportunity and not queued:
    press('Attack')
    log('thrust',hp())
   queued=opportunity
   montage=anim.get_current_active_montage()
   if b.get_editor_property('bIsAttacking') and montage and state()==S.IDLE and .85<=anim.montage_get_position(montage)<.94:
    press('Parry')
    log('parry',hp())
   yield
  yield from until(lambda:phase()==P.ENDING,2)
  log('ending',phase(),hp())
  assert not m.get_editor_property('EndScreenWidget')
  yield from wait(.8)
  origin=pos()
  press('Roll')
  for _ in range(12):
   steer(1,0)
   yield
  stage=lambda:m.get_editor_property('EndingStage')
  E=u.MordenEndingStage
  seen=[]
  deadline=time.monotonic()+120
  start_stage=time.monotonic()
  while phase()!=P.END_SCREEN:
   assert time.monotonic()<deadline,'ending timeout'
   assert phase()==P.ENDING and not m.get_editor_property('EndScreenWidget')
   assert pc.is_move_input_ignored() and pc.is_look_input_ignored()
   current=stage()
   if not seen or seen[-1]!=current:
    if seen: log('ending_stage_duration',str(seen[-1]),round(time.monotonic()-start_stage,3))
    seen.append(current)
    start_stage=time.monotonic()
    log('ending_stage',str(current))
   if current in (E.CINEMATIC,E.EPILOGUE):
    sequence=m.get_editor_property('EndingSequenceActor')
    expected='LS_Ending_v22' if current==E.CINEMATIC else 'LS_Epilogue_v01'
    assert sequence and sequence.get_sequence().get_name()==expected
    assert p.get_editor_property('hidden') and b.get_editor_property('hidden')
   if current==E.CREDITS:
    widget=m.get_editor_property('EndingCreditsWidget')
    assert widget and widget.is_in_viewport()
    assert not m.get_editor_property('EndingSequenceActor')
   yield
  log('ending_stage_duration',str(seen[-1]),round(time.monotonic()-start_stage,3))
  assert seen==[E.VICTORY,E.CINEMATIC,E.CREDITS,E.EPILOGUE],seen
  assert not m.get_editor_property('EndingSequenceActor') and not m.get_editor_property('EndingCreditsWidget')
  assert (pos()-origin).length()<1
  ui(-1)
  panel=m.get_editor_property('EndScreenWidget')
  assert panel and panel.is_in_viewport() and pc.get_editor_property('show_mouse_cursor')
  assert [a for a in u.ObjectIterator(u.UserWidget) if a.get_class()==panel.get_class() and a.is_in_viewport()]==[panel]
  log('end_screen',phase(),'locked','unique','cursor')
 log('PASS',hp(),b.get_editor_property('CurrentHealth'))
def runner():
 try:yield from run()
 except Exception:u.log_error('ROUTE '+traceback.format_exc())
 le.editor_request_end_play()
 yield from wait(1)
 u.unregister_slate_post_tick_callback(handle)
 u.SystemLibrary.quit_editor()
it=runner()
def tick(dt):next(it,None)
handle=u.register_slate_post_tick_callback(tick)
