"""Check the latest retry spawn before the next scripted attack can land."""
import time
import traceback
import unreal as u

editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
game = u.GameplayStatics
phase = u.MordenGamePhase

def until(predicate, timeout=15):
    deadline = time.monotonic() + timeout
    while not predicate():
        assert time.monotonic() < deadline, 'timeout'
        yield

def world():
    return editor.get_game_world()

def mode():
    return game.get_game_mode(world()) if world() else None

def check_fresh_retry(previous_mode):
    current = mode()
    if not current or current == previous_mode:
        return False
    player = game.get_player_character(world(), 0)
    boss = game.get_actor_of_class(world(), u.MordenBossCharacter)
    if not player or not boss or current.get_current_phase() != phase.FIRST_PARRY:
        return False
    hp = player.get_editor_property('CurrentHealth')
    boss_hp = boss.get_editor_property('CurrentHealth')
    starts = [a for a in game.get_all_actors_of_class(world(), u.PlayerStart)
              if a.get_editor_property('player_start_tag') == 'MordenArenaStart']
    assert len(starts) == 1
    distance = (player.get_actor_location() - starts[0].get_actor_location()).length()
    u.log(f'RETRY_FINAL fresh player={hp} boss={boss_hp} spawn_distance={distance:.2f}')
    assert hp == 90 and boss_hp == 300 and distance < 15
    return True

def run():
    levels.editor_request_begin_play()
    yield from until(lambda: mode() and mode().get_current_phase() == phase.START_SCREEN)
    initial = mode()
    player = game.get_player_character(world(), 0)
    boss = game.get_actor_of_class(world(), u.MordenBossCharacter)
    initial.get_editor_property('StartScreenWidget').get_editor_property('StartButton').on_clicked.broadcast()
    initial.set_current_phase(phase.COMBAT)
    assert game.apply_damage(player, 90, boss.get_controller(), boss, u.DamageType) > 0
    yield from until(lambda: mode().get_current_phase() == phase.RETRY_SCREEN)
    u.log('RETRY_FINAL player death reached retry screen')
    prior = mode()
    prior.restart_current_level()
    yield from until(lambda: check_fresh_retry(prior))
    # Let the first scripted parry fail naturally before repeating the retry.
    yield from until(lambda: mode().get_current_phase() == phase.RETRY_SCREEN, 15)
    u.log('RETRY_FINAL missed first parry reached retry screen')
    prior = mode()
    prior.restart_current_level()
    yield from until(lambda: check_fresh_retry(prior))
    u.log('RETRY_FINAL PASS')

def runner():
    try:
        yield from run()
    except Exception:
        u.log_error('RETRY_FINAL ' + traceback.format_exc())
    levels.editor_request_end_play()
    deadline = time.monotonic() + 1
    while time.monotonic() < deadline:
        yield
    u.unregister_slate_post_tick_callback(handle)
    u.SystemLibrary.quit_editor()

sequence = runner()
def tick(delta):
    next(sequence, None)
handle = u.register_slate_post_tick_callback(tick)
