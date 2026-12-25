import unreal as u
base='/Game/ProjectMorden/Maps/Tests/'
dest=base+'L_Tutorial_Test'
assert not u.EditorAssetLibrary.does_asset_exist(dest)
world=u.EditorLoadingAndSavingUtils.load_map(base+'L_ArenaEntrance_Test')
assert world
actors=u.get_editor_subsystem(u.EditorActorSubsystem)
v=u.Vector
cube=u.load_asset('/Engine/BasicShapes/Cube')
def spawn(cls,x,z,label):
    a=actors.spawn_actor_from_class(cls,v(x,0,z))
    a.set_actor_label(label)
    return a
def block(x,z,width,height,label):
    a=spawn(u.StaticMeshActor,x,z,label)
    a.static_mesh_component.set_static_mesh(cube)
    a.set_actor_scale3d(v(width/100,4.6,height/100))
    a.static_mesh_component.set_collision_profile_name('BlockAll')
for a in actors.get_all_level_actors():
    name=a.get_actor_label()
    loc=a.get_actor_location()
    if name in ['MordenTutorialStart','Tutorial_Start_Marker']:
        a.set_actor_location(v(-4000,0,loc.z),False,True)
    if name in ['Entrance_Test_Floor','Corridor_Wall_Left','Corridor_Wall_Right']:
        scale=a.get_actor_scale3d()
        a.set_actor_location(v(-1500,loc.y,loc.z),False,True)
        a.set_actor_scale3d(v(60,scale.y,scale.z))
block(-4400,150,40,300,'BackWall')
block(-3200,26,45,52,'JumpColumn')
block(-2550,220,260,180,'LowPassage')
for x,lesson in [(-3650,'MOVE'),(-3000,'JUMP'),(-2440,'CROUCH'),(-1050,'ROLL')]:
    a=spawn(u.MordenTutorialCheckpoint,x,150,'Pass_'+lesson)
    a.set_editor_property('lesson',getattr(u.MordenLesson,lesson))
spawn(u.MordenTutorialRockfall,-1500,90,'Rockfall')
vine=spawn(u.MordenTutorialVine,-600,140,'Vine')
mesh=vine.get_component_by_class(u.StaticMeshComponent)
mesh.set_static_mesh(cube)
vine.set_actor_scale3d(v(0.35,4.6,2.8))
for x in range(-4050,1300,650):
    light=spawn(u.PointLight,x,360,'GuideLight_'+str(x))
    comp=light.get_component_by_class(u.PointLightComponent)
    comp.set_mobility(u.ComponentMobility.MOVABLE)
    comp.set_intensity(3500)
    comp.set_cast_shadows(False)
assert u.EditorLoadingAndSavingUtils.save_map(world,dest)
u.log('TUTORIAL_MAP_READY')
