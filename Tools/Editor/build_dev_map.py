# -*- coding: utf-8 -*-
"""
EGE Bodycam - gelistirme haritasini (L_Dev_Sandbox) editorde elle tiklamadan uretir.

Tek basina calistirilmaz; Tools/Editor/build_content.py bu modulun build() islevini cagirir
(Tools/Bootstrap.ps1 de onu calistirir).

Uretilen sahne:
    - 40 x 40 m zemin ve birkac siper
    - Kapali, penceresiz, tek kapili karanlik bir oda (otomatik pozlama ve el feneri testleri icin)
    - Odanin girisinde fiziksel bir kapi (Faz 3)
    - Acik alanda, kasasi icinde kilitli bir kapi (tekme testi icin, Faz 3)
    - Alcak tavanli bir gecit (comelme ve ayaga kalkma denetimi icin, Faz 3)
    - Atis alani: farkli yuzey turlerinde dort levha ve arkalarinda beton duvar (delme testi icin, Faz 4)
    - NavMesh sinir hacmi ve uc dusman: ikisi karanlik odada, biri binanin arkasinda (Faz 6)
    - Gunes, gokyuzu, hacimsel sis ve bulut, sinirsiz post-process hacmi
    - Sis icinde huzmesi gorunen bir spot isik
    - PlayerStart

Betik EKLEYICIDIR: harita yoksa olusturur, varsa acar; her aktoru etiketiyle (label) arar ve
yalnizca eksik olanlari ekler. Var olan aktorlere ve elle yapilan degisikliklere dokunmaz.
Bu yuzden her fazda yeni aktorler eklenip betik tekrar calistirilabilir.
Bir aktoru yeniden uretmek icin haritadan sil ve betigi tekrar calistir.

Metinler ASCII'dir: betik, konsol kod sayfasi ne olursa olsun ayni davranmalidir.
"""

import unreal

MAP_PATH = "/Game/EGE/Maps/Dev/L_Dev_Sandbox"
CUBE_MESH_PATH = "/Engine/BasicShapes/Cube"   # 100 x 100 x 100 cm
DOOR_CLASS_PATH = "/Script/EGEBodycam.EGEDoor"
BLOCK_CLASS_PATH = "/Script/EGEBodycam.EGESurfaceBlock"
ENEMY_CLASS_PATH = "/Script/EGEBodycam.EGEEnemyCharacter"

# Fiziksel yuzey turleri: Config/DefaultEngine.ini ve Source/EGEBodycam/Core/EGECollision.h ile ayni siradadir.
SURFACE_CONCRETE = 1
SURFACE_DRYWALL = 2
SURFACE_WOOD = 3
SURFACE_METAL_THIN = 4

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
DOOR_PANEL_HEIGHT = 205.0        # Kanat, bosluktan biraz kisadir

# Acik alandaki kilitli kapi (kasa: iki dikme + lento)
YARD_DOOR_HINGE = unreal.Vector(0.0, -500.0, 0.0)
YARD_DOOR_WIDTH = 100.0
YARD_POST_SIZE = 20.0

# Alcak gecit: comelmis karakter (120 cm) sigar, ayaktaki (176 cm) sigmaz
CRAWL_CENTER = unreal.Vector(-300.0, -1000.0, 0.0)
CRAWL_LENGTH = 300.0
CRAWL_WIDTH = 160.0
CRAWL_CLEARANCE = 130.0
CRAWL_SLAB_THICKNESS = 10.0

# Dusmanlar: (etiket, konum). Z, kapsulun yari yuksekligidir (ayaklar zeminde).
ENEMY_SPAWN_Z = 90.0
ENEMIES = [
    ("Enemy_Room_A", unreal.Vector(1350.0, 160.0, ENEMY_SPAWN_Z)),
    ("Enemy_Room_B", unreal.Vector(1480.0, -170.0, ENEMY_SPAWN_Z)),
    ("Enemy_Behind_Building", unreal.Vector(1750.0, -1100.0, ENEMY_SPAWN_Z)),
]

# NavMesh sinir hacmi: varsayilan firca 200 cm'lik kuptur; olcekle butun zemini kaplar.
NAV_BRUSH_SIZE = 200.0
NAV_BOUNDS_HEIGHT = 800.0

# Atis alani: PlayerStart'in arkasinda (-X). Levhalar yan yana, arkalarinda beton duvar.
RANGE_PANEL_X = -1400.0
RANGE_BACKSTOP_X = -1700.0
RANGE_PANEL_WIDTH = 150.0
RANGE_PANEL_HEIGHT = 200.0
RANGE_PANEL_SPACING = 200.0
# (etiket, yuzey turu, kalinlik cm)
RANGE_PANELS = [
    ("Range_Panel_Drywall", SURFACE_DRYWALL, 12.0),
    ("Range_Panel_Wood", SURFACE_WOOD, 5.0),
    ("Range_Panel_MetalThin", SURFACE_METAL_THIN, 2.0),
    ("Range_Panel_Concrete", SURFACE_CONCRETE, 20.0),
]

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


# Haritada zaten bulunan aktor etiketleri; build_map() doldurur. spawn() bunlari atlar.
EXISTING_LABELS = set()
ADDED_LABELS = []


def spawn(actor_subsystem, actor_class, label, location, rotation=None):
    """Etiket haritada yoksa aktoru olusturur ve dondurur; varsa None dondurur."""
    if label in EXISTING_LABELS:
        return None

    rotation = rotation if rotation is not None else unreal.Rotator(0.0, 0.0, 0.0)
    actor = actor_subsystem.spawn_actor_from_class(actor_class, location, rotation)
    if actor is None:
        raise RuntimeError("aktor olusturulamadi: " + label)
    actor.set_actor_label(label)
    EXISTING_LABELS.add(label)
    ADDED_LABELS.append(label)
    return actor


def spawn_box(actor_subsystem, cube_mesh, label, center, size):
    """Merkezi ve boyutu (cm) verilen bir kutu yerlestirir."""
    actor = spawn(actor_subsystem, unreal.StaticMeshActor, label, center)
    if actor is None:
        return None
    component = actor.static_mesh_component
    component.set_static_mesh(cube_mesh)
    actor.set_actor_scale3d(unreal.Vector(size.x / 100.0, size.y / 100.0, size.z / 100.0))
    return actor


def spawn_surface_block(actor_subsystem, label, center, size, surface_index):
    """Yuzey turu tasiyan kutu (AEGESurfaceBlock). Mermi bu turun delme ve sekme degerleriyle karsilasir."""
    block_class = unreal.load_class(None, BLOCK_CLASS_PATH)
    if block_class is None:
        raise RuntimeError("blok sinifi yuklenemedi (proje derlendi mi?): " + BLOCK_CLASS_PATH)

    actor = spawn(actor_subsystem, block_class, label, center)
    if actor is None:
        return None
    set_property(actor, "block_size", size)
    surface = getattr(unreal.PhysicalSurface, "SURFACE_TYPE%d" % surface_index, None)
    if surface is None:
        warn("yuzey turu bulunamadi: SURFACE_TYPE%d (%s)" % (surface_index, label))
    else:
        set_property(actor, "surface", surface)
    return actor


def build_range(actor_subsystem):
    """Delme testi: dort levha ve arkalarinda mermiyi durduran beton duvar."""
    count = len(RANGE_PANELS)
    first_y = -RANGE_PANEL_SPACING * (count - 1) / 2.0
    for index, (label, surface_index, thickness) in enumerate(RANGE_PANELS):
        spawn_surface_block(actor_subsystem, label,
                            unreal.Vector(RANGE_PANEL_X, first_y + index * RANGE_PANEL_SPACING, RANGE_PANEL_HEIGHT / 2.0),
                            unreal.Vector(thickness, RANGE_PANEL_WIDTH, RANGE_PANEL_HEIGHT), surface_index)

    backstop_width = RANGE_PANEL_SPACING * (count + 1)
    spawn_surface_block(actor_subsystem, "Range_Backstop",
                        unreal.Vector(RANGE_BACKSTOP_X, 0.0, WALL_HEIGHT / 2.0),
                        unreal.Vector(WALL_THICKNESS, backstop_width, WALL_HEIGHT), SURFACE_CONCRETE)


def build_navigation(actor_subsystem):
    """Yapay zekanin yurudugu alani sinirlar. NavMesh'in kendisi oyun basinda uretilir (RuntimeGeneration=Dynamic)."""
    volume = spawn(actor_subsystem, unreal.NavMeshBoundsVolume, "NavBounds",
                   unreal.Vector(0.0, 0.0, NAV_BOUNDS_HEIGHT / 2.0 - FLOOR_THICKNESS))
    if volume is not None:
        volume.set_actor_scale3d(unreal.Vector(FLOOR_SIZE / NAV_BRUSH_SIZE, FLOOR_SIZE / NAV_BRUSH_SIZE,
                                               NAV_BOUNDS_HEIGHT / NAV_BRUSH_SIZE))


def build_enemies(actor_subsystem):
    enemy_class = unreal.load_class(None, ENEMY_CLASS_PATH)
    if enemy_class is None:
        raise RuntimeError("dusman sinifi yuklenemedi (proje derlendi mi?): " + ENEMY_CLASS_PATH)

    for label, location in ENEMIES:
        # Dusmanlar baslangicta kapiya (oyuncunun gelecegi yone, -X) bakar.
        spawn(actor_subsystem, enemy_class, label, location, unreal.Rotator(0.0, 0.0, 180.0))


def spawn_door(actor_subsystem, label, hinge_location, width, locked):
    """Fiziksel kapi (AEGEDoor). Mentese verilen noktadadir; kapali kanat +Y yonune uzanir."""
    door_class = unreal.load_class(None, DOOR_CLASS_PATH)
    if door_class is None:
        raise RuntimeError("kapi sinifi yuklenemedi (proje derlendi mi?): " + DOOR_CLASS_PATH)

    actor = spawn(actor_subsystem, door_class, label, hinge_location)
    if actor is None:
        return None
    set_property(actor, "door_width", width)
    set_property(actor, "door_height", DOOR_PANEL_HEIGHT)
    set_property(actor, "locked", locked)
    return actor


def build_doors(actor_subsystem, cube_mesh):
    """Odanin kapisi (kilitsiz) ve acik alanda kasasi icinde kilitli bir kapi."""
    # Oda kapisi: bosluk y = -DOOR_WIDTH/2 .. +DOOR_WIDTH/2 araligindadir; mentese sol kenardadir.
    room_front_x = ROOM_CENTER.x - ROOM_SIZE_X / 2.0
    spawn_door(actor_subsystem, "Room_Door",
               unreal.Vector(room_front_x, ROOM_CENTER.y - DOOR_WIDTH / 2.0, 0.0), DOOR_WIDTH, False)

    # Kilitli kapi: iki dikme ve bir lento arasinda. Tekmeyle kirilir.
    hx, hy = YARD_DOOR_HINGE.x, YARD_DOOR_HINGE.y
    post_z = DOOR_HEIGHT / 2.0
    spawn_box(actor_subsystem, cube_mesh, "Yard_Frame_Post_A",
              unreal.Vector(hx, hy - YARD_POST_SIZE / 2.0, post_z),
              unreal.Vector(YARD_POST_SIZE, YARD_POST_SIZE, DOOR_HEIGHT))
    spawn_box(actor_subsystem, cube_mesh, "Yard_Frame_Post_B",
              unreal.Vector(hx, hy + YARD_DOOR_WIDTH + YARD_POST_SIZE / 2.0, post_z),
              unreal.Vector(YARD_POST_SIZE, YARD_POST_SIZE, DOOR_HEIGHT))
    spawn_box(actor_subsystem, cube_mesh, "Yard_Frame_Lintel",
              unreal.Vector(hx, hy + YARD_DOOR_WIDTH / 2.0, DOOR_HEIGHT + YARD_POST_SIZE / 2.0),
              unreal.Vector(YARD_POST_SIZE, YARD_DOOR_WIDTH + 2.0 * YARD_POST_SIZE, YARD_POST_SIZE))
    spawn_door(actor_subsystem, "Yard_LockedDoor", YARD_DOOR_HINGE, YARD_DOOR_WIDTH, True)


def build_crawl_space(actor_subsystem, cube_mesh):
    """Iki yan duvar ve alcak bir tavan: X ekseni boyunca icinden gecilir."""
    cx, cy = CRAWL_CENTER.x, CRAWL_CENTER.y
    wall_offset = CRAWL_WIDTH / 2.0 + WALL_THICKNESS / 2.0
    for label, side in (("Crawl_Wall_A", -1.0), ("Crawl_Wall_B", 1.0)):
        spawn_box(actor_subsystem, cube_mesh, label,
                  unreal.Vector(cx, cy + side * wall_offset, CRAWL_CLEARANCE / 2.0),
                  unreal.Vector(CRAWL_LENGTH, WALL_THICKNESS, CRAWL_CLEARANCE))
    spawn_box(actor_subsystem, cube_mesh, "Crawl_Ceiling",
              unreal.Vector(cx, cy, CRAWL_CLEARANCE + CRAWL_SLAB_THICKNESS / 2.0),
              unreal.Vector(CRAWL_LENGTH, CRAWL_WIDTH + 2.0 * WALL_THICKNESS, CRAWL_SLAB_THICKNESS))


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
    sun_component = sun.get_component_by_class(unreal.DirectionalLightComponent) if sun is not None else None
    if sun_component is not None:
        sun_component.set_mobility(unreal.ComponentMobility.MOVABLE)
        set_property(sun_component, "intensity", SUN_INTENSITY_LUX)
        set_property(sun_component, "atmosphere_sun_light", True)

    sky_light = spawn(actor_subsystem, unreal.SkyLight, "SkyLight", unreal.Vector(0.0, 0.0, 1200.0))
    sky_component = sky_light.get_component_by_class(unreal.SkyLightComponent) if sky_light is not None else None
    if sky_component is not None:
        sky_component.set_mobility(unreal.ComponentMobility.MOVABLE)
        set_property(sky_component, "real_time_capture", True)

    spawn(actor_subsystem, unreal.SkyAtmosphere, "SkyAtmosphere", unreal.Vector(0.0, 0.0, 0.0))
    spawn(actor_subsystem, unreal.VolumetricCloud, "VolumetricCloud", unreal.Vector(0.0, 0.0, 0.0))

    fog = spawn(actor_subsystem, unreal.ExponentialHeightFog, "HeightFog", unreal.Vector(0.0, 0.0, 100.0))
    fog_component = fog.get_component_by_class(unreal.ExponentialHeightFogComponent) if fog is not None else None
    if fog_component is not None:
        set_property(fog_component, "fog_density", FOG_DENSITY)
        set_property(fog_component, "enable_volumetric_fog", True)

    # Sisin icinde huzmesi gorunmesi gereken spot isik (acik alanda, odanin yaninda)
    spot = spawn(actor_subsystem, unreal.SpotLight, "Spot_VolumetricTest",
                 unreal.Vector(300.0, -900.0, 450.0), unreal.Rotator(0.0, -70.0, 0.0))
    spot_component = spot.get_component_by_class(unreal.SpotLightComponent) if spot is not None else None
    if spot_component is not None:
        spot_component.set_mobility(unreal.ComponentMobility.MOVABLE)
        set_property(spot_component, "intensity", SPOT_INTENSITY)
        set_property(spot_component, "volumetric_scattering_intensity", SPOT_SCATTERING)

    volume = spawn(actor_subsystem, unreal.PostProcessVolume, "PPV_Global", unreal.Vector(0.0, 0.0, 0.0))
    if volume is None:
        return
    set_property(volume, "unbound", True)
    try:
        settings = volume.get_editor_property("settings")
        settings.set_editor_property("override_auto_exposure_method", True)
        settings.set_editor_property("auto_exposure_method", unreal.AutoExposureMethod.AEM_HISTOGRAM)
        volume.set_editor_property("settings", settings)
    except Exception as error:  # pylint: disable=broad-except
        warn("post-process pozlama ayari yapilamadi (%s)" % error)


def build_map():
    level_subsystem = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actor_subsystem = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)

    cube_mesh = unreal.load_asset(CUBE_MESH_PATH)
    if cube_mesh is None:
        raise RuntimeError("motor mesh'i yuklenemedi: " + CUBE_MESH_PATH)

    EXISTING_LABELS.clear()
    del ADDED_LABELS[:]

    if unreal.EditorAssetLibrary.does_asset_exist(MAP_PATH):
        if not level_subsystem.load_level(MAP_PATH):
            raise RuntimeError("harita acilamadi: " + MAP_PATH)
        for actor in actor_subsystem.get_all_level_actors():
            EXISTING_LABELS.add(actor.get_actor_label())
        log("harita var, eksik aktorler eklenecek (%d aktor bulundu)" % len(EXISTING_LABELS))
    elif not level_subsystem.new_level(MAP_PATH):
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
    build_doors(actor_subsystem, cube_mesh)
    build_crawl_space(actor_subsystem, cube_mesh)
    build_range(actor_subsystem)
    build_navigation(actor_subsystem)
    build_enemies(actor_subsystem)
    build_lighting(actor_subsystem)

    spawn(actor_subsystem, unreal.PlayerStart, "PlayerStart",
          unreal.Vector(-600.0, 0.0, 120.0), unreal.Rotator(0.0, 0.0, 0.0))

    if not ADDED_LABELS:
        log("harita guncel, eklenecek aktor yok: " + MAP_PATH)
        return

    if not level_subsystem.save_current_level():
        raise RuntimeError("harita kaydedilemedi: " + MAP_PATH)

    log("harita kaydedildi, %d aktor eklendi (%s): %s" % (len(ADDED_LABELS), ", ".join(ADDED_LABELS), MAP_PATH))


def build():
    """build_content.py tarafindan cagrilir. Hata durumunda istisna firlatir."""
    build_map()
