import unreal, json, pathlib

root = pathlib.Path(unreal.Paths.project_dir())
assets = unreal.AssetToolsHelpers.get_asset_tools()
asset_path = '/Game/ProjectMorden/Blueprints/BP_MordenArenaEntrance_Test'
bp = unreal.load_asset(asset_path)
if not bp:
    factory = unreal.BlueprintFactory()
    factory.set_editor_property('parent_class', unreal.load_class(None, '/Script/Project_Morden.MordenArenaEntrance'))
    bp = assets.create_asset('BP_MordenArenaEntrance_Test', '/Game/ProjectMorden/Blueprints', unreal.Blueprint, factory)
    assert bp
    unreal.BlueprintEditorLibrary.compile_blueprint(bp)
    assert unreal.EditorAssetLibrary.save_loaded_asset(bp)

map_path = '/Game/ProjectMorden/Maps/Tests/L_ArenaEntrance_Test'
assert not unreal.EditorAssetLibrary.does_asset_exist(map_path), 'Test map already exists; inspect before replacing'
world = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).new_level(map_path)
assert world
actor_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
floor = actor_sub.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(0, 0, -10))
floor.set_actor_label('Entrance_Test_Floor')
floor.static_mesh_component.set_static_mesh(unreal.load_asset('/Engine/BasicShapes/Cube'))
floor.set_actor_scale3d(unreal.Vector(30, 12, 0.2))
floor.static_mesh_component.set_collision_profile_name('BlockAll')
for tag, x in [('MordenTutorialStart', -800), ('MordenArenaStart', 400)]:
    start = actor_sub.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(x, 0, 100))
    start.set_actor_label(tag)
    start.set_editor_property('player_start_tag', tag)
entrance = actor_sub.spawn_actor_from_class(bp.generated_class(), unreal.Vector(0, 0, 150))
entrance.set_actor_label('ArenaEntrance_Test')
for label, x in [('Tutorial_Start_Marker', -800), ('Arena_Start_Marker', 400)]:
    marker = actor_sub.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(x, 0, 2))
    marker.set_actor_label(label)
    marker.static_mesh_component.set_static_mesh(unreal.load_asset('/Engine/BasicShapes/Cube'))
    marker.set_actor_scale3d(unreal.Vector(0.8, 0.8, 0.04))
    marker.static_mesh_component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
sun = actor_sub.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(0, 0, 500), unreal.Rotator(-45, 0, 0))
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
world.get_world_settings().set_editor_property('default_game_mode', unreal.load_class(None, '/Game/ProjectMorden/Blueprints/BP_ThirdPersonGameMode.BP_ThirdPersonGameMode_C'))
assert unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level()
report = {'map':map_path, 'blueprint':asset_path, 'actors':len(actor_sub.get_all_level_actors())}
(root/'Saved/arena_entrance_setup.json').write_text(json.dumps(report, indent=2), encoding='utf-8')
unreal.log('ARENA_ENTRANCE_SETUP_PASS')
