"""Rebuild only ProjectMorden's December gameplay layer. Never save vendor sublevels."""
import unreal as u
lib=u.EditorAssetLibrary
for name in ['A_P11_Roll_225_ai3d_s43_v03_s103_v2_fin','A_P17_Thrust_s39_a10f_fin_s101_v2',
             'A_P19_HitFront_ai3d_rc02_ft_s49x_s112_v1','A_P21_Death_v66_s60','A_Park_ParryRecoil_S155_tail11']:
    dest='/Game/ProjectMorden/Animations/December/'+name
    clip=u.load_asset(dest) if lib.does_asset_exist(dest) else lib.duplicate_asset('/Game/YOONG/_Test/S172_20261224/'+name,dest)
    clip.set_editor_property('force_root_lock',True)
    clip.set_editor_property('root_motion_root_lock',u.RootMotionRootLock.ANIM_FIRST_FRAME)
    assert lib.save_loaded_asset(clip,False)
path='/Game/ProjectMorden/Maps/L_Morden_Gameplay_20261225'
world=u.EditorLoadingAndSavingUtils.load_map(path)
assert world
actors=u.get_editor_subsystem(u.EditorActorSubsystem)
def put(label,cls,xyz,yaw):
    existing=[a for a in actors.get_all_level_actors() if a.get_actor_label()==label]
    assert len(existing)<=1
    obj=existing[0] if existing else actors.spawn_actor_from_class(cls,u.Vector(*xyz))
    obj.set_actor_label(label)
    obj.set_actor_location_and_rotation(u.Vector(*xyz),u.Rotator(0,0,yaw),False,True)
    return obj
for name,pos,yaw in [('MordenArenaStart',(1631,0,99),0),('MordenTutorialStart',(-10150,-6104,1301),55)]:
    put(name,u.PlayerStart,pos,yaw).set_editor_property('player_start_tag',name)
for lesson,x,y,z,yaw in [('MOVE',-10101,-4629,1350,104.6),('JUMP',-6926,-1542,750,-54.1),
                          ('CROUCH',-6143,-4735,750,-77.9),('ROLL',-4718,-2629,260,85.2)]:
    cp=put('Checkpoint_'+lesson,u.MordenTutorialCheckpoint,(x,y,z),yaw)
    cp.set_actor_scale3d(u.Vector(2.5,400/225,1))
    cp.set_editor_property('lesson',getattr(u.MordenLesson,lesson))
for number,point in enumerate([(-4948,-4165,600),(-4694,-3534,425),(-4839,-2870,250)],1):
    put('Rockfall_'+str(number),u.MordenTutorialRockfall,point,0).set_editor_property('tags',['MordenBoulder'])
gate=put('SouthEntrance',u.MordenArenaEntrance,(-3022,0,150),0)
gate.set_editor_property('tags',['MordenFogGate'])
vine=put('VineCollision',u.MordenTutorialVine,(-3265,0,350),0)
vine.set_editor_property('tags',['MordenVineGate'])
mesh=vine.get_component_by_class(u.StaticMeshComponent)
mesh.set_static_mesh(u.load_asset('/Engine/BasicShapes/Cube'))
mesh.set_editor_property('hidden_in_game',True)
vine.set_actor_scale3d(u.Vector(0.38,5,7))
assert u.EditorLoadingAndSavingUtils.save_map(world,path)
u.log('MARK Layer saved')
