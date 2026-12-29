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
 log(m.get_current_phase())
 screen=m.get_editor_property('StartScreenWidget')
 log('title',[a.get_name() for a in u.ObjectIterator(u.UserWidget) if 'WBP_Title_C_' in a.get_name()])
 screen.get_editor_property('StartButton').on_clicked.broadcast()
 yield from wait(1)
 m.set_current_phase(u.MordenGamePhase.COMBAT)
 assert g.apply_damage(p,1000,b.get_controller(),b,u.DamageType)>0
 yield from wait(.4)
 log('death',p.get_current_action_state(),[a.get_name() for a in u.ObjectIterator(u.UserWidget) if a.get_name().startswith('WBP_Death_C_')])
 assert p.get_current_action_state()==u.MordenActionState.DEAD
 yield from wait(3.7)
 log('retry',m.get_current_phase())
 assert m.get_current_phase()==u.MordenGamePhase.RETRY_SCREEN
 m.restart_current_level()
 yield from wait(2)
 w=ed.get_game_world()
 m=g.get_game_mode(w)
 p=g.get_player_character(w,0)
 log('restart',m.get_current_phase(),p.get_actor_location().to_tuple(),p.get_editor_property('CurrentHealth'))
 assert m.get_current_phase()==u.MordenGamePhase.FIRST_PARRY and p.get_editor_property('CurrentHealth')==90
 start,=[a for a in g.get_all_actors_of_class(w,u.PlayerStart) if a.get_editor_property("player_start_tag")=="MordenArenaStart"]
 assert (p.get_actor_location()-start.get_actor_location()).length()<15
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
