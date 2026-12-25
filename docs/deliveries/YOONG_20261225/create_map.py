import unreal as u
maps='/Game/ProjectMorden/Maps/'
layer=maps+'L_Morden_Gameplay_20261225'
dest=maps+'L_Morden_Main_20261225'
assert not u.EditorAssetLibrary.does_asset_exist(dest)
a=u.get_editor_subsystem(u.EditorActorSubsystem)
if not u.EditorAssetLibrary.does_asset_exist(layer):
    w=u.EditorLoadingAndSavingUtils.new_blank_map(False)
    start=a.spawn_actor_from_class(u.PlayerStart,u.Vector(1550,0,100))
    start.set_actor_label('MordenArenaStart')
    start.set_editor_property('player_start_tag','MordenArenaStart')
    boss=a.spawn_actor_from_class(u.load_class(None,'/Game/ProjectMorden/Blueprints/BP_MordenBoss_Test.BP_MordenBoss_Test_C'),u.Vector(1850,0,137),u.Rotator(0,0,180))
    boss.set_actor_scale3d(u.Vector(1.5,1.5,1.5))
    boss.set_actor_label('MordenBoss')
    assert u.EditorLoadingAndSavingUtils.save_map(w,layer)
w=u.EditorLoadingAndSavingUtils.load_map('/Game/YOONG/Maps/L_Main_20261216_torch')
assert w
assert u.EditorLevelUtils.add_level_to_world(w,layer,u.LevelStreamingAlwaysLoaded)
assert u.EditorLoadingAndSavingUtils.save_map(w,dest)
w=u.EditorLoadingAndSavingUtils.load_map(dest)
aa=a.get_all_level_actors()
for label in ('MordenBoss','MordenArenaStart','PlayerStart_Tutorial'):
    assert len([x for x in aa if x.get_actor_label()==label])==1,label
u.log('MARK25 '+str((len(aa),len(u.EditorLevelUtils.get_levels(w)))))
