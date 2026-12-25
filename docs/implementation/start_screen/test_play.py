import unreal, time, json, pathlib, traceback

root = pathlib.Path(unreal.Paths.project_dir())
level = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
editor = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
result = {'checks':[], 'errors':[]}
guided = unreal.SystemLibrary.parse_param(unreal.SystemLibrary.get_command_line(), 'TestTutorial')
test_map = 'L_Tutorial_Test' if guided else 'L_ArenaEntrance_Test'
stage = 0
stamp = time.monotonic()
started = stamp

def check(name, condition, detail=''):
    assert condition, name + ': ' + str(detail)
    result['checks'].append(name)
    unreal.log('ENTRANCE_CHECK_PASS ' + name)

def finish():
    (root/'Saved/start_flow_play.json').write_text(json.dumps(result,ensure_ascii=False,indent=2),encoding='utf-8')
    unreal.unregister_slate_post_tick_callback(handle)
    unreal.SystemLibrary.quit_editor()

def tick(dt):
    global stage, stamp
    try:
        now = time.monotonic()
        elapsed = now - stamp
        if now - started > 100:
            raise RuntimeError('Test timeout at stage '+str(stage))
        if stage == 0 and elapsed > 2:
            assert unreal.EditorLoadingAndSavingUtils.load_map('/Game/ProjectMorden/Maps/Tests/'+test_map)
            level.editor_request_begin_play()
            stage = 1; stamp = now
        elif stage == 1 and elapsed > 2:
            world = editor.get_game_world()
            if not world: return
            gm = unreal.GameplayStatics.get_game_mode(world)
            player = unreal.GameplayStatics.get_player_character(world,0)
            if not gm or not player: return
            if not result.get('screenshot_requested'):
                result['screenshot_requested']=True
                unreal.SystemLibrary.execute_console_command(world,'Shot SHOWUI filename='+str(root/'Saved/StartScreen.png')+' -nosuffix')
                stamp=now
                return
            check('menu_phase',gm.get_current_phase()==unreal.MordenGamePhase.START_SCREEN)
            check('menu_world_paused',unreal.GameplayStatics.is_game_paused(world))
            screen=gm.get_editor_property('StartScreenWidget')
            check('menu_visible',screen and screen.is_in_viewport())
            check('menu_hud_hidden',not gm.get_editor_property('GameHUDWidget'))
            controller=unreal.GameplayStatics.get_player_controller(world,0)
            check('menu_move_blocked',controller.is_move_input_ignored())
            check('menu_look_blocked',controller.is_look_input_ignored())
            check('menu_cursor_visible',controller.get_editor_property('show_mouse_cursor'))
            button=screen.get_editor_property('StartButton')
            check('start_button_exists',button and button.get_is_enabled())
            button.on_clicked.broadcast()
            check('tutorial_start',gm.get_current_phase()==unreal.MordenGamePhase.TUTORIAL)
            check('tutorial_world_resumed',not unreal.GameplayStatics.is_game_paused(world))
            check('menu_removed',not gm.get_editor_property('StartScreenWidget') and not screen.is_in_viewport())
            check('tutorial_hud_visible',gm.get_editor_property('GameHUDWidget').is_in_viewport())
            check('tutorial_move_restored',not controller.is_move_input_ignored())
            check('tutorial_look_restored',not controller.is_look_input_ignored())
            check('tutorial_cursor_hidden',not controller.get_editor_property('show_mouse_cursor'))
            hud=gm.get_editor_property('GameHUDWidget')
            gm.start_tutorial()
            check('repeated_start_ignored',gm.get_current_phase()==unreal.MordenGamePhase.TUTORIAL and gm.get_editor_property('GameHUDWidget')==hud)
            check('tutorial_spawn', player.get_actor_location().x < -600, str(player.get_actor_location()))
            boss=unreal.GameplayStatics.get_actor_of_class(world,unreal.load_class(None,'/Script/Project_Morden.MordenBossCharacter'))
            check('boss_waits_in_tutorial',boss and abs(boss.get_actor_location().x-1100)<1)
            if guided:
                check('guide_visible',gm.get_editor_property('TutorialGuide').is_in_viewport())
                check('move_lesson',gm.get_editor_property('CurrentLesson')==unreal.MordenLesson.MOVE)
                unreal.SystemLibrary.execute_console_command(world,'Shot SHOWUI filename='+str(root/'Saved/TutorialHint.png')+' -nosuffix')
                stage=40;stamp=now
                return
            player.character_movement.disable_movement()
            entrance = unreal.GameplayStatics.get_actor_of_class(world,unreal.load_class(None,'/Script/Project_Morden.MordenArenaEntrance'))
            check('initial_gate_open', not entrance.has_triggered_entrance())
            player.set_actor_location(unreal.Vector(0,0,100),False,True)
            stage=2;stamp=now
        elif 40 <= stage <= 46:
            world=editor.get_game_world();gm=unreal.GameplayStatics.get_game_mode(world)
            player=unreal.GameplayStatics.get_player_character(world,0)
            pc=unreal.GameplayStatics.get_player_controller(world,0)
            def go(x,sweep=False):
                player.set_actor_location(unreal.Vector(x,0,player.get_actor_location().z),sweep,True)
            def lesson():
                return gm.get_editor_property('CurrentLesson')
            if stage==40 and elapsed>0.6:
                go(0)
                check('early_gate_blocked',gm.get_current_phase()==unreal.MordenGamePhase.TUTORIAL)
                go(-3000)
                check('out_of_order_ignored',lesson()==unreal.MordenLesson.MOVE)
                go(-3650)
                check('jump_hint',lesson()==unreal.MordenLesson.JUMP)
                go(-3320)
                go(-3000,True)
                check('column_blocks_walk',player.get_actor_location().x < -3200)
                player.jump()
                stage=41;stamp=now
            elif stage==41 and elapsed>0.32:
                go(-3000,True)
                check('jump_pass',lesson()==unreal.MordenLesson.CROUCH,str(player.get_actor_location()))
                stage=42;stamp=now
            elif stage==42 and elapsed>0.85:
                go(-2440,True)
                check('passage_blocks_standing',player.get_actor_location().x < -2675)
                player.crouch()
                stage=43;stamp=now
            elif stage==43 and elapsed>0.35:
                go(-2370,True)
                check('crouch_pass',lesson()==unreal.MordenLesson.ROLL,str(player.get_actor_location()))
                player.un_crouch()
                go(-1500)
                stage=44;stamp=now
            elif stage==44 and elapsed>2.6:
                check('rockfall_knockback',player.get_actor_location().x < -1510,str(player.get_actor_location()))
                check('rockfall_no_damage',player.get_editor_property('CurrentHealth')==90)
                check('rockfall_no_restart',lesson()==unreal.MordenLesson.ROLL)
                go(-1050)
                check('attack_hint',lesson()==unreal.MordenLesson.ATTACK)
                vine=unreal.GameplayStatics.get_actor_of_class(world,unreal.MordenTutorialVine)
                unreal.GameplayStatics.apply_damage(vine,10,pc,player,unreal.DamageType)
                check('one_hit_not_enough',lesson()==unreal.MordenLesson.ATTACK)
                unreal.GameplayStatics.apply_damage(vine,10,pc,player,unreal.DamageType)
                check('gate_hint',lesson()==unreal.MordenLesson.GATE)
                go(-750)
                go(0,True)
                check('guide_removed',not gm.get_editor_property('TutorialGuide'))
                stage=2;stamp=now
        elif stage == 2 and elapsed > 0.65:
            # BossIntro
            world=editor.get_game_world();gm=unreal.GameplayStatics.get_game_mode(world)
            pc=unreal.GameplayStatics.get_player_controller(world,0)
            boss=unreal.GameplayStatics.get_actor_of_class(world,unreal.load_class(None,'/Script/Project_Morden.MordenBossCharacter'))
            check('intro_phase',gm.get_current_phase()==unreal.MordenGamePhase.BOSS_INTRO)
            check('intro_camera',isinstance(pc.get_view_target(),unreal.CameraActor))
            check('intro_input',pc.is_move_input_ignored() and pc.is_look_input_ignored())
            check('intro_speed',abs(unreal.GameplayStatics.get_global_time_dilation(world)-1)<0.001)
            check('intro_boss_wait',abs(boss.get_actor_location().x-1100)<1)
            check('intro_hud_hidden',not gm.get_editor_property('GameHUDWidget').is_visible())
            stage=20;stamp=now
        elif stage == 20 and elapsed > 2.6:
            world=editor.get_game_world();gm=unreal.GameplayStatics.get_game_mode(world)
            player=unreal.GameplayStatics.get_player_character(world,0)
            entrance=unreal.GameplayStatics.get_actor_of_class(world,unreal.load_class(None,'/Script/Project_Morden.MordenArenaEntrance'))
            pc=unreal.GameplayStatics.get_player_controller(world,0)
            check('intro_view_restored',pc.get_view_target()==player)
            check('intro_input_restored',not pc.is_move_input_ignored() and not pc.is_look_input_ignored())
            check('intro_hud_restored',gm.get_editor_property('GameHUDWidget').is_visible())
            check('entry_first_parry',gm.get_current_phase()==unreal.MordenGamePhase.FIRST_PARRY)
            check('entry_recorded',entrance.has_triggered_entrance())
            boss=unreal.GameplayStatics.get_actor_of_class(world,unreal.load_class(None,'/Script/Project_Morden.MordenBossCharacter'))
            check('boss_activates_after_entry',boss and boss.get_actor_location().x<1090,str(boss.get_actor_location()))
            check('slow_motion_0_4',abs(unreal.GameplayStatics.get_global_time_dilation(world)-0.4)<0.001)
            player.set_actor_location(unreal.Vector(-650,0,100),True,False)
            check('gate_blocks_exit',player.get_actor_location().x > -250,str(player.get_actor_location()))
            gm.set_current_phase(unreal.MordenGamePhase.COMBAT)
            player.set_actor_location(unreal.Vector(500,0,100),False,True)
            player.set_actor_location(unreal.Vector(0,0,100),False,True)
            stage=3;stamp=now
        elif stage == 3 and elapsed > 1:
            world=editor.get_game_world();gm=unreal.GameplayStatics.get_game_mode(world)
            check('duplicate_entry_ignored',gm.get_current_phase()==unreal.MordenGamePhase.COMBAT)
            check('normal_speed_restored',abs(unreal.GameplayStatics.get_global_time_dilation(world)-1)<0.001)
            boss=unreal.GameplayStatics.get_actor_of_class(world,unreal.load_class(None,'/Script/Project_Morden.MordenBossCharacter'))
            player=unreal.GameplayStatics.get_player_character(world,0)
            pc=unreal.GameplayStatics.get_player_controller(world,0)
            applied=unreal.GameplayStatics.apply_damage(boss,999.0,pc,player,unreal.DamageType)
            check('lethal_damage',applied>0)
            check('ending_phase',gm.get_current_phase()==unreal.MordenGamePhase.ENDING)
            check('ending_no_hud',not gm.get_editor_property('GameHUDWidget'))
            check('ending_motion_stopped',player.get_velocity().length()<0.1)
            stage=30;stamp=now
        elif stage == 30 and elapsed>0.7:
            world=editor.get_game_world();gm=unreal.GameplayStatics.get_game_mode(world)
            check('ending_waits_for_fade',gm.get_current_phase()==unreal.MordenGamePhase.ENDING and not gm.get_editor_property('EndScreenWidget'))
            stage=31;stamp=now
        elif stage == 31 and elapsed>2:
            world=editor.get_game_world();gm=unreal.GameplayStatics.get_game_mode(world)
            check('end_screen_phase',gm.get_current_phase()==unreal.MordenGamePhase.END_SCREEN)
            panel=gm.get_editor_property('EndScreenWidget')
            check('end_screen_visible',panel and panel.is_in_viewport())
            check('end_screen_cursor',unreal.GameplayStatics.get_player_controller(world,0).get_editor_property('show_mouse_cursor'))
            gm.handle_ending_finished()
            check('end_screen_unique',panel==gm.get_editor_property('EndScreenWidget'))
            unreal.SystemLibrary.execute_console_command(world,'Shot SHOWUI filename='+str(root/'Saved/EndingScreen.png')+' -nosuffix')
            stage=32;stamp=now
        elif stage == 32 and elapsed>1:
            world=editor.get_game_world();gm=unreal.GameplayStatics.get_game_mode(world)
            panel=gm.get_editor_property('EndScreenWidget')
            panel.get_editor_property('RetryButton').on_clicked.broadcast()
            stage=4;stamp=now
        elif stage == 4 and elapsed > 3:
            world=editor.get_game_world()
            if not world:return
            gm=unreal.GameplayStatics.get_game_mode(world)
            player=unreal.GameplayStatics.get_player_character(world,0)
            if not gm or not player:return
            check('retry_first_parry',gm.get_current_phase()==unreal.MordenGamePhase.FIRST_PARRY)
            check('retry_skips_menu',not gm.get_editor_property('StartScreenWidget'))
            check('retry_hud_visible',gm.get_editor_property('GameHUDWidget').is_in_viewport())
            check('retry_arena_spawn',player.get_actor_location().x>250,str(player.get_actor_location()))
            entrance=unreal.GameplayStatics.get_actor_of_class(world,unreal.load_class(None,'/Script/Project_Morden.MordenArenaEntrance'))
            check('retry_gate_closed',entrance.has_triggered_entrance())
            level.editor_request_end_play()
            stage=5;stamp=now
        elif stage == 5 and elapsed>2:
            check('pie_stopped',not level.is_in_play_in_editor())
            assert unreal.EditorLoadingAndSavingUtils.load_map('/Game/ProjectMorden/Maps/L_Morden_Main')
            level.editor_request_begin_play()
            stage=6;stamp=now
        elif stage == 6 and elapsed>2:
            world=editor.get_game_world()
            if not world:return
            gm=unreal.GameplayStatics.get_game_mode(world)
            player=unreal.GameplayStatics.get_player_character(world,0)
            if not gm or not player:return
            check('existing_main_first_parry',gm.get_current_phase()==unreal.MordenGamePhase.FIRST_PARRY)
            check('existing_main_no_menu',not gm.get_editor_property('StartScreenWidget'))
            check('existing_main_player_spawn',player.get_actor_location().x>1000,str(player.get_actor_location()))
            level.editor_request_end_play()
            stage=7;stamp=now
        elif stage == 7 and elapsed>2:
            check('existing_main_pie_stopped',not level.is_in_play_in_editor())
            result['success']=True
            finish()
        elif stage == 99 and elapsed>2:
            finish()
    except Exception:
        result['errors'].append(traceback.format_exc())
        unreal.log_error(result['errors'][-1])
        level.editor_request_end_play()
        stage=99;stamp=time.monotonic()

handle=unreal.register_slate_post_tick_callback(tick)
