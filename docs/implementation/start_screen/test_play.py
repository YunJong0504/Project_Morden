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
        if now - started > 180:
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
            stage=50;stamp=now
        elif 50 <= stage <= 56:
            world=editor.get_game_world()
            if not world:return
            gm=unreal.GameplayStatics.get_game_mode(world)
            player=unreal.GameplayStatics.get_player_character(world,0)
            pc=unreal.GameplayStatics.get_player_controller(world,0)
            if not gm or not player or not pc:return
            boss=unreal.GameplayStatics.get_actor_of_class(world,unreal.load_class(None,'/Script/Project_Morden.MordenBossCharacter'))
            phase=gm.get_current_phase()
            phases=unreal.MordenGamePhase
            hp=player.get_editor_property('CurrentHealth')
            speed=unreal.GameplayStatics.get_global_time_dilation(world)
            if elapsed>45:
                raise RuntimeError(f'stage={stage} phase={phase} hp={hp} player={player.get_actor_location()} boss={boss.get_actor_location()}')
            # First attack left unanswered, then combat death after a successful retry.
            if stage in (50,54):
                if phase!=phases.RETRY_SCREEN:return
                widgets=[w for w in unreal.ObjectIterator(unreal.UserWidget) if w.get_class()==gm.get_editor_property('RetryScreenWidgetClass') and w.is_in_viewport()]
                if not widgets:return
                label='miss' if stage==50 else 'death'
                check(label+'_health',hp==(60 if stage==50 else 0),str(hp))
                result[label+'_hp']=hp
                check(label+'_retry_panel',len(widgets)==1 and widgets[0].is_in_viewport())
                check(label+'_hud_removed',not gm.get_editor_property('GameHUDWidget'))
                check(label+'_cursor',pc.get_editor_property('show_mouse_cursor'))
                check(label+'_speed',abs(speed-1)<0.001)
                widgets[0].get_editor_property('RetryButton').on_clicked.broadcast()
                stage+=1;stamp=now
            elif stage in (51,55) and elapsed>1:
                label='miss' if stage==51 else 'death'
                check(label+'_checkpoint',phase==phases.FIRST_PARRY and player.get_actor_location().x>250)
                check(label+'_reset',hp==90 and boss.get_editor_property('CurrentHealth')==300)
                check(label+'_input',not pc.get_editor_property('show_mouse_cursor') and not pc.is_move_input_ignored())
                check(label+'_hud',gm.get_editor_property('GameHUDWidget').is_in_viewport() and not gm.get_editor_property('TutorialGuide'))
                check(label+'_idle',player.get_current_action_state()==unreal.MordenActionState.IDLE)
                check(label+'_controls',not pc.is_look_input_ignored() and not unreal.GameplayStatics.is_game_paused(world))
                for key in ['bIsAttackWindowActive','bIsParryWindowActive','bHasEmpoweredThrustOpportunity','bIsCurrentAttackEmpowered']:
                    check(label+'_'+key,not player.get_editor_property(key))
                for key in ['bIsAttackWindowActive','bIsAttacking','bIsParryReacting','bIsEmpoweredHitReacting','DashStateTimeRemaining']:
                    check(label+'_boss_'+key,not boss.get_editor_property(key))
                check(label+'_dash_reset',boss.get_editor_property('DashDirection').length()<0.001)
                check(label+'_gate',unreal.GameplayStatics.get_actor_of_class(world,unreal.MordenArenaEntrance).has_triggered_entrance())
                check(label+'_slow',abs(speed-0.4)<0.001)
                stage+=1;stamp=now
            # Drive the real Enhanced Input binding during the attack montage.
            elif stage in (52,56):
                if phase==phases.RETRY_SCREEN:raise AssertionError(f'Parry missed at stage {stage}, hp={hp}')
                if player.get_editor_property('bIsParryWindowActive'):
                    result['window_'+str(stage)]=True
                if phase==phases.COMBAT:
                    check('parry_window_'+str(stage),result.get('window_'+str(stage)))
                    check('parry_success_'+str(stage),boss.get_editor_property('bIsParryReacting') and hp==90)
                    check('parry_speed_'+str(stage),abs(speed-1)<0.001)
                    if stage==52:
                        stage=53
                    else:
                        player.set_actor_location(unreal.Vector(0,0,100),False,True)
                        stage=3
                    stamp=now
                    return
                if boss.get_editor_property('bIsAttacking') and 'input_'+str(stage) not in result:
                    anim=boss.mesh.get_anim_instance()
                    pos=anim.montage_get_position(boss.get_editor_property('AttackMontage'))
                    if pos<0.95:return
                    subs=[sub for sub in unreal.ObjectIterator(unreal.EnhancedInputLocalPlayerSubsystem) if sub.get_outer().get_name().startswith('LocalPlayer_')]
                    check('input_subsystem_'+str(stage),len(subs)==1,str(subs))
                    action=unreal.load_asset('/Game/ProjectMorden/Input/Actions/IA_Parry')
                    subs[0].inject_input_vector_for_action(action,unreal.Vector(1,0,0),[],[])
                    result['input_'+str(stage)]=pos
            elif stage==53 and elapsed>0.35:
                check('before_death_buff',player.get_editor_property('bHasEmpoweredThrustOpportunity'))
                unreal.GameplayStatics.apply_damage(boss,10,pc,player,unreal.DamageType)
                check('before_death_boss_hp',boss.get_editor_property('CurrentHealth')==290)
                for expected in (60,30,0):
                    unreal.GameplayStatics.apply_damage(player,30,boss.get_controller(),boss,unreal.DamageType)
                    check('combat_hp_'+str(expected),player.get_editor_property('CurrentHealth')==expected)
                stage=54;stamp=now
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
