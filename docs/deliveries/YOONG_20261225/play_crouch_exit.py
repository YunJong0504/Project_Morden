"""PIE crouch exit checks in the December main map. Closes editor on completion."""
import unreal as u, time, traceback
ed=u.get_editor_subsystem(u.UnrealEditorSubsystem)
le=u.get_editor_subsystem(u.LevelEditorSubsystem)
g=u.GameplayStatics
V=u.Vector
def log(*v):u.log('DEC '+str(v))
def wait(s):
 t=time.monotonic()
 while time.monotonic()-t<s:yield
def run(inside):
 yield from wait(1)
 le.editor_request_begin_play()
 yield from wait(3)
 w=ed.get_game_world()
 p=g.get_player_character(w,0)
 m=g.get_game_mode(w)
 m.get_editor_property('StartScreenWidget').get_editor_property('StartButton').on_clicked.broadcast()
 yield from wait(1)
 sub,=[a for a in u.ObjectIterator(u.EnhancedInputLocalPlayerSubsystem) if a.get_outer().get_name().startswith('LocalPlayer_')]
 def press(key):sub.inject_input_vector_for_action(u.load_asset('/Game/ProjectMorden/Input/Actions/IA_'+key),V(1,0,0),[],[])
 def move(x,y,z):
  p.set_actor_location_and_rotation(V(x,y,z),u.Rotator(),False,True)
  p.character_movement.stop_movement_immediately()
 def lesson():return str(m.get_editor_property('CurrentLesson'))
 for pos in [(-10101,-4629,1300),(-6926,-1542,750),(-6143,-4735,700)]:
  move(*pos)
  yield from wait(.3)
 log('standing',lesson())
 assert m.get_editor_property('CurrentLesson')==u.MordenLesson.CROUCH
 def guide():
  return [c.get_active_widget_index() for c in u.ObjectIterator(u.WidgetSwitcher) if 'WBP_KeyGuide_C_' in c.get_path_name() and c.get_name()=='Switcher']
 log('inside',guide())
 assert 2 in guide()
 if inside=='walk':
  move(-6245,-4240,700)
  yield from wait(.5)
  clock=lambda:g.get_time_seconds(w)
  t=clock()
  while p.get_actor_location().y>-4400 and clock()-t<3:
   press('Crouch')
   p.add_movement_input(V(.21,-.978,0),1,True)
   yield
  log('entry',lesson(),p.get_actor_location().to_tuple(),p.get_editor_property('bIsCrouched'))
  assert p.get_editor_property('bIsCrouched')
  t=clock()
  while p.get_actor_location().y>-4800 and clock()-t<4:
   if p.get_actor_location().y>-4540:press('Crouch')
   p.add_movement_input(V(.21,-.978,0),1,True)
   yield
  log('exit',lesson(),p.get_actor_location().to_tuple(),p.get_editor_property('bIsCrouched'))
 elif inside=='inside':
  for _ in range(8):
   press('Crouch')
   yield
 else:
  move(-6245,-4240,700)
  yield from wait(.5)
  for _ in range(12):
   press('Crouch')
   yield
  assert p.get_editor_property('bIsCrouched')
  yield from wait(.6)
  assert not p.get_editor_property('bIsCrouched')
  move(-6143,-4735,700)
 yield from wait(.25)
 log('early',inside,lesson(),guide())
 assert m.get_editor_property('CurrentLesson')==u.MordenLesson.ROLL and 3 in guide()
 move(-4718,-2629,260)
 yield from wait(.25)
 assert m.get_editor_property('CurrentLesson')==u.MordenLesson.ATTACK and 4 in guide()
 log('PASS',inside)
def runner():
 try:
  for inside in ('walk','early','inside'):
   yield from run(inside)
   le.editor_request_end_play()
   yield from wait(2)
 except Exception:
  log(traceback.format_exc())
  le.editor_request_end_play()
  yield from wait(2)
 u.unregister_slate_post_tick_callback(handle)
 u.SystemLibrary.quit_editor()
it=runner()
def tick(dt):next(it,None)
handle=u.register_slate_post_tick_callback(tick)
