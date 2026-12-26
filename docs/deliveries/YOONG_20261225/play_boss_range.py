"""PIE boss damage probes. Offsets in cm after aim lock. Closes editor."""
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
def run(dash,distance,side,defense):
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
 D=u.MordenDashState
 state=lambda:b.get_editor_property('CurrentDashState')
 attacking=lambda:b.get_editor_property('bIsAttacking')
 hp=lambda:p.get_editor_property('CurrentHealth')
 clock=lambda:g.get_time_seconds(w)
 anim=b.mesh.get_anim_instance()
 points=b.get_components_by_class(u.SceneComponent)
 root,tip=[next(x for x in points if x.get_name()=='SwordTrace'+key) for key in ('Start','End')]
 base=b.get_actor_location()
 front=b.get_actor_forward_vector()
 right=b.get_actor_right_vector()
 def place(y):
  v=base+front*distance+right*y
  p.set_actor_location_and_rotation(V(v.x,v.y,99),u.Rotator(yaw=b.get_actor_rotation().yaw+180),False,True)
  p.character_movement.stop_movement_immediately()
 place(0 if dash else side)
 # Probe the retreat with the live arena wall, a pursuing player, and both AI choices.
 if defense in ('wall','follow','auto','priority','leave'):
  if defense=='wall':
   b.set_actor_location(base-front*3000,True,True)
   wall=b.get_actor_location()
   assert 1<(wall-base).length()<2999
   b.set_actor_location(wall+front*15,False,True)
   base=b.get_actor_location()
   place(0)
  m.set_current_phase(P.FIRST_PARRY if defense=='auto' else P.COMBAT)
  if defense=='priority':
   yield from until(lambda:state()==D.TELEGRAPH,2)
   assert not attacking() and (base-b.get_actor_location()).length()<5
   u.log('RETREAT priority PASS')
   return
  if defense!='auto':b.start_attack()
  begin=clock()
  while not attacking():
   elapsed=clock()-begin
   assert hp()==90 and elapsed<1.1
   if defense=='follow':
    p.set_actor_location(b.get_actor_location()+front*distance+V(0,0,-42),False,True)
   if defense=='leave' and elapsed>.15:
    p.set_actor_location(base+front*500+V(0,0,-42),False,True)
    yield from until(lambda:state()==D.TELEGRAPH,2)
    assert not attacking() and hp()==90
    u.log('RETREAT leave PASS')
    return
   yield
  retreat=clock()-begin
  delta=p.get_actor_location()-b.get_actor_location()
  gap=(delta.x**2+delta.y**2)**.5
  moved=(base-b.get_actor_location()).length()
  u.log('RETREAT '+str((defense,retreat,gap,moved)))
  if defense=='auto':
   assert 199<=gap<=205 and retreat<.8
  else:
   assert .79<=retreat<.9 and gap<140
   if defense=='wall':assert moved<20
   else:assert moved>70
  return
 m.set_current_phase(P.COMBAT)
 if dash:
  b.start_dash()
  yield from until(lambda:state()==D.WAITING)
  assert hp()==90
  place(side)
  yield from until(lambda:state()==D.DASHING)
 else:
  before=clock()
  b.start_attack()
  while not attacking():
   assert hp()==90 and clock()-before<1.1
   yield
  if distance<=140 and side==0:
   offset=p.get_actor_location()-b.get_actor_location()
   gap=(offset.x**2+offset.y**2)**.5
   u.log('RETREAT '+str((distance,gap,clock()-before)))
   assert 199.9<=gap<=205 and clock()>before
  else:assert clock()==before
 assert hp()==90
 start=clock()
 contact=[]
 hits=[]
 pressed=False
 roll_test=defense in ('RecoveryRoll','ExpiredRoll')
 input_time=.69 if dash else .85
 if roll_test:
  input_time=(.88 if dash else .99)-(.55 if defense=='RecoveryRoll' else .78)
 recovery=None
 acted=False
 valid_samples=0
 sampled_distances=[]
 span=(.37,.55) if dash else (.94,1.04)
 while True:
  elapsed=clock()-start
  assert elapsed<5
  if dash and state()==D.RECOVERY and recovery is None:recovery=elapsed
  mont=anim.get_current_active_montage()
  pos=anim.montage_get_position(mont) if mont else -1
  if defense and not pressed and elapsed>=input_time:
   press('Roll' if roll_test else defense)
   pressed=True
  action=p.get_current_action_state()
  if action in (u.MordenActionState.PARRYING,u.MordenActionState.ROLLING):acted=True
  if hp()!=(hits[-1][2] if hits else 90):hits.append((round(elapsed,4),round(pos,4),hp()))
  if (not dash or (state()==D.DASHING and elapsed>.55)) and span[0]<=pos<=span[1]:
   valid_samples+=1
   delta=p.get_actor_location()-b.get_actor_location()
   sampled_distances.append(round((delta.x**2+delta.y**2)**.5,1))
   traces=u.SystemLibrary.sphere_trace_multi_for_objects(w,root.get_world_location(),tip.get_world_location(),5,[u.ObjectTypeQuery.OBJECT_TYPE_QUERY3],False,[b],u.DrawDebugTrace.NONE,True)
   if any(p in h.to_tuple() for h in (traces or [])):contact.append(round(elapsed,4))
  if (dash and state() not in (D.DASHING,D.RECOVERY)) or (not dash and not attacking()):break
  yield
 if sampled_distances:
  radii=sum(a.capsule_component.get_scaled_capsule_radius() for a in (b,p))
  u.log('BOSSGAP '+str((distance,side,min(sampled_distances),max(sampled_distances),round(radii,1))))
 travel=(b.get_actor_location()-base).length()
 row=('dash' if dash else 'basic',distance,side,defense,round(travel,1),valid_samples,contact[:1],hits,hp(),b.get_editor_property('bIsParryReacting'))
 u.log('BOSSCASE '+str(row))
 assert len(hits)<=1 and hp() in (60,90)
 if dash:
  assert recovery and abs(recovery-1.283)<.08
  assert not hits or hits[0][0]<recovery
 if defense:
  assert acted
  if roll_test:
   assert contact and (contact[0]-input_time)>.4
   assert hp()==(90 if defense=='RecoveryRoll' else 60)
  else:assert hp()==(60 if dash and defense=='Parry' else 90)
  if defense=='Parry':assert row[-1]==(not dash)
 else:
  assert valid_samples and bool(contact)==bool(hits)
  if not dash and side==0 and distance<=225:assert hp()==60
 return row

def runner():
 try:
  yield from wait(1)
  cases=[(False,x,0,'') for x in (120,180,219,225,250,275,300,350)]
  cases+=[(False,190,y,'') for y in (-150,-100,-50,50,100,150)]
  cases+=[(True,x,0,'') for x in (180,400,600,800,920,1000,1100,1130,1200,1300)]
  cases+=[(True,1100,y,'') for y in (-150,-100,-50,50,100,150)]
  cases+=[(d,1130 if d else 219,0,key) for d in (False,True) for key in ('Parry','Roll')]
  if '-BossEdges' in u.SystemLibrary.get_command_line():
   cases=[(False,x,0,'') for x in (100,120,130,140,150,160,170,180,310,320,330,340)]
   cases+=[(True,x,0,'') for x in (120,1130,1250,1300)]
  if '-BossRetreat' in u.SystemLibrary.get_command_line():
   for name in ('priority','auto','leave','follow','wall'):
    yield from run(False,110,0,name)
    le.editor_request_end_play()
    yield from wait(.4)
   u.log('RETREAT PASS')
   cases=[]
  if '-BossRoll' in u.SystemLibrary.get_command_line():
   cases=[(d,1355 if d else 444,0,key) for d in (False,True) for key in ('RecoveryRoll','ExpiredRoll')]
  rows=[]
  for case in cases:
   rows.append((yield from run(*case)))
   le.editor_request_end_play()
   yield from wait(.4)
  for d in (('basic','dash') if any(not r[3] for r in rows) else ()):
   assert {r[8] for r in rows if r[0]==d and not r[3]}=={60,90}
  u.log('BOSSCASE PASS')
 except Exception:
  u.log_error('BOSSCASE '+traceback.format_exc())
  le.editor_request_end_play()
  yield from wait(1)
 u.unregister_slate_post_tick_callback(handle)
 u.SystemLibrary.quit_editor()
it=runner()
def tick(dt):next(it,None)
handle=u.register_slate_post_tick_callback(tick)
