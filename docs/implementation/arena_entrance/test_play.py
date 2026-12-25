import unreal, time, json, pathlib, traceback

root = pathlib.Path(unreal.Paths.project_dir())
level = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
editor = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
result = {'checks':[], 'errors':[]}
stage = 0
stamp = time.monotonic()
started = stamp

def check(name, condition, detail=''):
    assert condition, name + ': ' + str(detail)
    result['checks'].append(name)
    unreal.log('ENTRANCE_CHECK_PASS ' + name)

def finish():
    (root/'Saved/arena_entrance_play.json').write_text(json.dumps(result,ensure_ascii=False,indent=2),encoding='utf-8')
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
            assert unreal.EditorLoadingAndSavingUtils.load_map('/Game/ProjectMorden/Maps/Tests/L_ArenaEntrance_Test')
            level.editor_request_begin_play()
            stage = 1; stamp = now
        elif stage == 1 and elapsed > 2:
            world = editor.get_game_world()
            if not world: return
            gm = unreal.GameplayStatics.get_game_mode(world)
            player = unreal.GameplayStatics.get_player_character(world,0)
            if not gm or not player: return
            if gm.get_current_phase() == unreal.MordenGamePhase.START_SCREEN:
                screen=gm.get_editor_property('StartScreenWidget')
                assert screen and screen.is_in_viewport()
                screen.get_editor_property('StartButton').on_clicked.broadcast()
            check('tutorial_start', gm.get_current_phase() == unreal.MordenGamePhase.TUTORIAL)
            check('tutorial_spawn', player.get_actor_location().x < -600, str(player.get_actor_location()))
            boss=unreal.GameplayStatics.get_actor_of_class(world,unreal.load_class(None,'/Script/Project_Morden.MordenBossCharacter'))
            check('boss_waits_in_tutorial',boss and abs(boss.get_actor_location().x-1100)<1)
            player.character_movement.disable_movement()
            entrance = unreal.GameplayStatics.get_actor_of_class(world,unreal.load_class(None,'/Script/Project_Morden.MordenArenaEntrance'))
            check('initial_gate_open', not entrance.has_triggered_entrance())
            player.set_actor_location(unreal.Vector(0,0,100),False,True)
            stage=2;stamp=now
        elif stage == 2 and elapsed > 3.3:  # BossIntro
            world=editor.get_game_world();gm=unreal.GameplayStatics.get_game_mode(world)
            player=unreal.GameplayStatics.get_player_character(world,0)
            entrance=unreal.GameplayStatics.get_actor_of_class(world,unreal.load_class(None,'/Script/Project_Morden.MordenArenaEntrance'))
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
            gm.restart_current_level()
            stage=4;stamp=now
        elif stage == 4 and elapsed > 3:
            world=editor.get_game_world()
            if not world:return
            gm=unreal.GameplayStatics.get_game_mode(world)
            player=unreal.GameplayStatics.get_player_character(world,0)
            if not gm or not player:return
            check('retry_first_parry',gm.get_current_phase()==unreal.MordenGamePhase.FIRST_PARRY)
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
