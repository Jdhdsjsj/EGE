# -*- coding: utf-8 -*-
"""
EGE Bodycam - gelistirme haritasini (L_Dev_Sandbox) editorde elle tiklamadan uretir.

Calistirma (Tools/Bootstrap.ps1 bunu kendisi yapar):
    UnrealEditor-Cmd.exe <proje>.uproject -ExecutePythonScript="<repo>/Tools/Editor/build_dev_map.py" -unattended -nosplash -nullrhi

Uretilen sahne:
    - 40 x 40 m zemin ve birkac siper
    - Kapali, penceresiz, tek kapili karanlik bir oda (otomatik pozlama ve el feneri testleri icin)
    - Gunes, gokyuzu, hacimsel sis ve bulut, sinirsiz post-process hacmi
    - Sis icinde huzmesi gorunen bir spot isik
    - PlayerStart

Harita zaten varsa dokunmaz. Zorla yeniden uretmek icin haritayi silip tekrar calistir.
Metinler ASCII'dir: betik, konsol kod sayfasi ne olursa olsun ayni davranmalidir.
"""

import unreal

MAP_PATH = "/Game/EGE/Maps/Dev/L_Dev_Sandbox"
CUBE_MESH_PATH = "/Engine/BasicShapes/Cube"   # 100 x 100 x 100 cm

# Olculer santimetre cinsindendir.
FLOOR_SIZE = 4000.0
FLOOR_THICKNESS = 20.0
WALL_HEIGHT = 300.0
WALL_THICKNESS = 20.0
ROOM_CENTER = unreal.Vector(1200.0, 0.0, 0.0)
ROOM_SIZE_X = 800.0
ROOM_SIZE_Y = 600.0
DOOR_WIDTH = 110.0
DOOR_HEIGHT = 210.0

SUN_INTENSITY_LUX = 6.0          # Kapali, gri gun
SUN_ROTATION = unreal.Rotator(0.0, -38.0, 135.0)   # (roll, pitch, yaw)
SPOT_INTENSITY = 20000.0
SPOT_SCATTERING = 2.0
FOG_DENSITY = 0.03


def log(message):
    unreal.log("[EGE build_dev_map] " + message)


def warn(message):
    unreal.log_warning("[EGE build_dev_map] " + message)


def set_property(target, name, value):
    """Bir ozelligi ayarlar; motor surumunde ad farkliysa haritayi bozmadan uyarir."""
    try:
        target.set_editor_property(name, value)
        return True
    except Exception as error:  # pylint: disable=broad-except
        warn("ozellik ayarlanamadi: %s.%s (%s)" % (type(target).__name__, name, error))
        return False


def spawn(actor_subsystem, actor_class, label, location, rotation=None):
    rotation = rotation if rotation is not None else unreal.Rotator(0.0, 0.0, 0.0)
    actor = actor_subsystem.spawn_actor_from_class(actor_class, location, rotation)
    if actor is None:
        raise RuntimeError("aktor olusturulamadi: " + label)
    actor.set_actor_label(label)
    return actor


def spawn_box(actor_subsystem, cube_mesh, label, center, size):
    """Merkezi ve boyutu (cm) verilen bir kutu yerlestirir."""
    actor = spawn(actor_subsystem, unreal.StaticMeshActor, label, center)
    component = actor.static_mesh_component
    component.set_static_mesh(cube_mesh)
    actor.set_actor_scale3d(unreal.Vector(size.x / 100.0, size.y / 100.0, size.z / 100.0))
    return actor


def build_room(actor_subsystem, cube_mesh):
    """Tek kapili, penceresiz, tavanli oda. Kapi -X yuzundedir (PlayerStart'a bakar)."""
    half_x = ROOM_SIZE_X / 2.0
    half_y = ROOM_SIZE_Y / 2.0
    wall_z = WALL_HEIGHT / 2.0
    cx, cy = ROOM_CENTER.x, ROOM_CENTER.y

    # Arka (+X) ve iki yan duvar
    spawn_box(actor_subsystem, cube_mesh, "Room_Wall_Back",
              unreal.Vector(cx + half_x, cy, wall_z),
              unreal.Vector(WALL_THICKNESS, ROOM_SIZE_Y, WALL_HEIGHT))
    spawn_box(actor_subsystem, cube_mesh, "Room_Wall_Left",
              unreal.Vector(cx, cy - half_y, wall_z),
              unreal.Vector(ROOM_SIZE_X, WALL_THICKNESS, WALL_HEIGHT))
    spawn_box(actor_subsystem, cube_mesh, "Room_Wall_Right",
              unreal.Vector(cx, cy + half_y, wall_z),
              unreal.Vector(ROOM_SIZE_X, WALL_THICKNESS, WALL_HEIGHT))

    # On duvar (-X): kapi boslugunun iki yani ve ustu
    side_width = (ROOM_SIZE_Y - DOOR_WIDTH) / 2.0
    side_offset = DOOR_WIDTH / 2.0 + side_width / 2.0
    spawn_box(actor_subsystem, cube_mesh, "Room_Wall_Front_A",
              unreal.Vector(cx - half_x, cy - side_offset, wall_z),
              unreal.Vector(WALL_THICKNESS, side_width, WALL_HEIGHT))
    spawn_box(actor_subsystem, cube_mesh, "Room_Wall_Front_B",
              unreal.Vector(cx - half_x, cy + side_offset, wall_z),
              unreal.Vector(WALL_THICKNESS, side_width, WALL_HEIGHT))
    lintel_height = WALL_HEIGHT - DOOR_HEIGHT
    spawn_box(actor_subsystem, cube_mesh, "Room_Wall_Front_Lintel",
              unreal.Vector(cx - half_x, cy, DOOR_HEIGHT + lintel_height / 2.0),
              unreal.Vector(WALL_THICKNESS, DOOR_WIDTH, lintel_height))

    # Tavan
    spawn_box(actor_subsystem, cube_mesh, "Room_Ceiling",
              unreal.Vector(cx, cy, WALL_HEIGHT + WALL_THICKNESS / 2.0),
              unreal.Vector(ROOM_SIZE_X + WALL_THICKNESS, ROOM_SIZE_Y + WALL_THICKNESS, WALL_THICKNESS))


def build_lighting(actor_subsystem):
    sun = spawn(actor_subsystem, unreal.DirectionalLight, "Sun", unreal.Vector(0.0, 0.0, 1000.0), SUN_ROTATION)
    sun_component = sun.get_component_by_class(unreal.DirectionalLightComponent)
    if sun_component is not None:
        sun_component.set_mobility(unreal.ComponentMobility.MOVABLE)
        set_property(sun_component, "intensity", SUN_INTENSITY_LUX)
        set_property(sun_component, "atmosphere_sun_light", True)

    sky_light = spawn(actor_subsystem, unreal.SkyLight, "SkyLight", unreal.Vector(0.0, 0.0, 1200.0))
    sky_component = sky_light.get_component_by_class(unreal.SkyLightComponent)
    if sky_component is not None:
        sky_component.set_mobility(unreal.ComponentMobility.MOVABLE)
        set_property(sky_component, "real_time_capture", True)

    spawn(actor_subsystem, unreal.SkyAtmosphere, "SkyAtmosphere", unreal.Vector(0.0, 0.0, 0.0))
    spawn(actor_subsystem, unreal.VolumetricCloud, "VolumetricCloud", unreal.Vector(0.0, 0.0, 0.0))

    fog = spawn(actor_subsystem, unreal.ExponentialHeightFog, "HeightFog", unreal.Vector(0.0, 0.0, 100.0))
    fog_component = fog.get_component_by_class(unreal.ExponentialHeightFogComponent)
    if fog_component is not None:
        set_property(fog_component, "fog_density", FOG_DENSITY)
        set_property(fog_component, "enable_volumetric_fog", True)

    # Sisin icinde huzmesi gorunmesi gereken spot isik (acik alanda, odanin yaninda)
    spot = spawn(actor_subsystem, unreal.SpotLight, "Spot_VolumetricTest",
                 unreal.Vector(300.0, -900.0, 450.0), unreal.Rotator(0.0, -70.0, 0.0))
    spot_component = spot.get_component_by_class(unreal.SpotLightComponent)
    if spot_component is not None:
        spot_component.set_mobility(unreal.ComponentMobility.MOVABLE)
        set_property(spot_component, "intensity", SPOT_INTENSITY)
        set_property(spot_component, "volumetric_scattering_intensity", SPOT_SCATTERING)

    volume = spawn(actor_subsystem, unreal.PostProcessVolume, "PPV_Global", unreal.Vector(0.0, 0.0, 0.0))
    set_property(volume, "unbound", True)
    try:
        settings = volume.get_editor_property("settings")
        settings.set_editor_property("override_auto_exposure_method", True)
        settings.set_editor_property("auto_exposure_method", unreal.AutoExposureMethod.AEM_HISTOGRAM)
        volume.set_editor_property("settings", settings)
    except Exception as error:  # pylint: disable=broad-except
        warn("post-process pozlama ayari yapilamadi (%s)" % error)


def build_map():
    if unreal.EditorAssetLibrary.does_asset_exist(MAP_PATH):
        log("harita zaten var, dokunulmadi: " + MAP_PATH)
        return

    level_subsystem = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actor_subsystem = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)

    cube_mesh = unreal.load_asset(CUBE_MESH_PATH)
    if cube_mesh is None:
        raise RuntimeError("motor mesh'i yuklenemedi: " + CUBE_MESH_PATH)

    if not level_subsystem.new_level(MAP_PATH):
        raise RuntimeError("harita olusturulamadi: " + MAP_PATH)

    # Zemin (ust yuzeyi z = 0)
    spawn_box(actor_subsystem, cube_mesh, "Floor",
              unreal.Vector(0.0, 0.0, -FLOOR_THICKNESS / 2.0),
              unreal.Vector(FLOOR_SIZE, FLOOR_SIZE, FLOOR_THICKNESS))

    # Acik alanda siper kutulari
    spawn_box(actor_subsystem, cube_mesh, "Cover_Crate_A",
              unreal.Vector(400.0, 500.0, 50.0), unreal.Vector(100.0, 100.0, 100.0))
    spawn_box(actor_subsystem, cube_mesh, "Cover_Crate_B",
              unreal.Vector(520.0, 560.0, 75.0), unreal.Vector(120.0, 120.0, 150.0))
    spawn_box(actor_subsystem, cube_mesh, "Cover_Barrier",
              unreal.Vector(-300.0, 700.0, 45.0), unreal.Vector(300.0, 40.0, 90.0))

    build_room(actor_subsystem, cube_mesh)
    build_lighting(actor_subsystem)

    spawn(actor_subsystem, unreal.PlayerStart, "PlayerStart",
          unreal.Vector(-600.0, 0.0, 120.0), unreal.Rotator(0.0, 0.0, 0.0))

    if not level_subsystem.save_current_level():
        raise RuntimeError("harita kaydedilemedi: " + MAP_PATH)

    log("harita olusturuldu ve kaydedildi: " + MAP_PATH)


def main():
    try:
        build_map()
    except Exception as error:  # pylint: disable=broad-except
        unreal.log_error("[EGE build_dev_map] BASARISIZ: %s" % error)
    finally:
        # Editor gozetimsiz calisirken betik bittiginde kapanmali.
        unreal.SystemLibrary.quit_editor()


main()
