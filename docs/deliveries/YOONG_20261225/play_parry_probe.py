"""PIE: real parry input and follow-ups, no reposition after setup. Exits editor."""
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
def run(mode,first,distance,side,at,delay):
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
 clock=lambda:g.get_time_seconds(w)
 real=lambda:g.get_real_time_seconds(w)
 prop=p.get_editor_property
 hp=lambda:prop('CurrentHealth')
 bhp=lambda:b.get_editor_property('CurrentHealth')
 window=lambda:prop('bIsParryWindowActive')
 reaction=lambda:b.get_editor_property('bIsParryReacting')
 opportunity=lambda:prop('bHasEmpoweredThrustOpportunity')
 def gap():
  v=p.get_actor_location()-b.get_actor_location()
  return round((v.x**2+v.y**2)**.5,1)
 target=b.get_actor_location()+b.get_actor_forward_vector()*distance+b.get_actor_right_vector()*side
 p.set_actor_location_and_rotation(V(target.x,target.y,99),u.Rotator(yaw=b.get_actor_rotation().yaw+180),False,True)
 p.character_movement.stop_movement_immediately()
 if mode=='window':b.set_actor_tick_enabled(False)
 m.set_current_phase(P.FIRST_PARRY if first else P.COMBAT)
 assert abs(g.get_global_time_dilation(w)-(.4 if first else 1))<.01
 if mode=='window':
  press('Parry')
  yield from until(window)
  a,r=clock(),real()
  yield from until(lambda:not window())
  active,wall=clock()-a,real()-r
  yield from until(lambda:p.get_current_action_state()==u.MordenActionState.IDLE)
  u.log('PROBE '+str(('window',first,active,wall,clock()-a,real()-r)))
  assert abs(active-.2)<.03 and abs(wall-(.5 if first else .2))<.04 and abs(clock()-a-1)<.04
  return
 if not first:b.start_attack()
 anim=b.mesh.get_anim_instance()
 yield from until(lambda:b.get_editor_property('bIsAttacking'))
 montage=anim.get_current_active_montage()
 pos=lambda:anim.montage_get_position(montage)
 yield from until(lambda:pos()>=at)
 sent=round(pos(),4)
 before=gap()
 press('Parry')
 yield from until(lambda:reaction() or hp()<90 or m.get_current_phase()==P.RETRY_SCREEN or pos()>1.16)
 ok=reaction()
 u.log('PROBE '+str(('timing',first,distance,side,at,sent,before,ok,hp(),str(m.get_current_phase()))))
 if not ok:
  assert not opportunity()
  if not side and at<=1.02:
   assert hp()==60 or m.get_current_phase()==P.RETRY_SCREEN
   if first:
    yield from until(lambda:m.get_current_phase()==P.RETRY_SCREEN)
    u.log('PROBE RETRY '+str(at))
  return
 assert hp()==90 and opportunity() and m.get_current_phase()==P.COMBAT and abs(g.get_global_time_dilation(w)-1)<.01
 a=clock()
 start=gap()
 if delay<0:
  yield from until(lambda:not reaction())
  u.log('PROBE '+str(('expiry',first,clock()-a,opportunity(),bhp())))
  assert not opportunity() and bhp()==300
  return
 yield from until(lambda:clock()-a>=delay)
 eligible=opportunity()
 press('Attack')
 attack=None
 events=[]
 while clock()-a<delay+1.45:
  if attack is None and p.get_current_action_state()==u.MordenActionState.ATTACKING:
   attack=(round(clock()-a,4),prop('bIsCurrentAttackEmpowered'),gap())
  if bhp()!=(events[-1][1] if events else 300):events.append((round(clock()-a,4),bhp(),gap()))
  yield
 u.log('PROBE '+str(('counter',first,distance,side,at,delay,start,eligible,attack,events,hp())))
 assert len(events)<=1
 if delay==0:
  assert attack and attack[1] and hp()==90
  if distance==219:assert bhp()==270

def runner():
 try:
  yield from wait(1)
  cases=[('window',first,500,0,0,0) for first in (False,True)]
  for first in (False,True):
   cases+=[('timing',first,219,0,t,0) for t in (.74,.78,.8,.82,.85,.97,.99,1.02)]
  cases+=[('range',False,x,0,.85,0) for x in (100,120,140,150,180,225,250,275,300,310,320,330)]
  cases+=[('range',False,190,y,.85,0) for y in (-50,50)]
  cases+=[('delay',False,219,0,.85,t) for t in (-1,.5,1,1.5,2)]
  edges=[('range',False,x,0,.85,0) for x in (311,315,318,319)]
  edges+=[('delay',False,219,0,.85,t) for t in (2.6,2.7,2.75,2.9)]
  cases=edges if '-ProbeEdges' in u.SystemLibrary.get_command_line() else cases+edges
  for case in cases:
   yield from run(*case)
   le.editor_request_end_play()
   yield from wait(.4)
  u.log('PROBE PASS')
 except Exception:
  u.log_error('PROBE '+traceback.format_exc())
  le.editor_request_end_play()
  yield from wait(1)
 u.unregister_slate_post_tick_callback(handle)
 u.SystemLibrary.quit_editor()
it=runner()
def tick(dt):next(it,None)
handle=u.register_slate_post_tick_callback(tick)
