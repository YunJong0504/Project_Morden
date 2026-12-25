import unreal
level=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
assert unreal.EditorLoadingAndSavingUtils.load_map('/Game/ProjectMorden/Maps/Tests/L_ArenaEntrance_Test')
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
labels={a.get_actor_label() for a in actors.get_all_level_actors()}
for label,y in [('Corridor_Wall_Left',-250),('Corridor_Wall_Right',250)]:
    if label in labels:continue
    a=actors.spawn_actor_from_class(unreal.StaticMeshActor,unreal.Vector(0,y,150))
    a.set_actor_label(label)
    a.static_mesh_component.set_static_mesh(unreal.load_asset('/Engine/BasicShapes/Cube'))
    a.set_actor_scale3d(unreal.Vector(30,0.5,3))
    a.static_mesh_component.set_collision_profile_name('BlockAll')
if 'Arena_Test_Boss' not in labels:
    boss=actors.spawn_actor_from_class(unreal.load_class(None,'/Game/ProjectMorden/Blueprints/BP_MordenBoss_Test.BP_MordenBoss_Test_C'),unreal.Vector(1100,0,135),unreal.Rotator(0,180,0))
    boss.set_actor_label('Arena_Test_Boss')
    boss.set_actor_scale3d(unreal.Vector(1.5,1.5,1.5))
assert level.save_current_level()
unreal.log('ARENA_TEST_MAP_COMPLETED')
