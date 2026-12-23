# -*- coding: utf-8 -*-
"""
EGE Bodycam - gorev haritasini (L_Depot) editorde elle tiklamadan uretir.

Tek basina calistirilmaz; Tools/Editor/build_content.py bu modulun build() islevini cagirir.

Haritanin kendisi depot_plan.py icinde bir liste olarak tarif edilir (Unreal'a bagli degildir ve
ayrica sinanir); bu betik o listeyi aktorlere cevirir ve gece, yagmur sonrasi bir atmosfer ekler.

Betik EKLEYICIDIR: harita yoksa olusturur, varsa acar; her aktoru etiketiyle arar ve yalnizca
eksik olanlari ekler. Bir aktoru yeniden uretmek icin haritadan sil ve betigi tekrar calistir.

Harita gri kutudur: butun yapi AEGESurfaceBlock kutularindan olusur. Megascans / Fab asset'leri
eklendiginde kutular gercek mesh'lerle degistirilir (Docs/Asset-Listesi.md).
Metinler ASCII'dir.
"""

import unreal

import depot_plan

MAP_PATH = "/Game/EGE/Maps/Depot/L_Depot"

CLASS_PATHS = {
    "block": "/Script/EGEBodycam.EGESurfaceBlock",
    "glass": "/Script/EGEBodycam.EGEGlassPane",
    "door": "/Script/EGEBodycam.EGEDoor",
    "light": "/Script/EGEBodycam.EGELightFixture",
    "breaker": "/Script/EGEBodycam.EGEBreakerPanel",
    "enemy": "/Script/EGEBodycam.EGEEnemyCharacter",
    "hostage": "/Script/EGEBodycam.EGEHostage",
    "zone": "/Script/EGEBodycam.EGEMissionZone",
    "ambience": "/Script/EGEBodycam.EGEAmbienceActor",
}

DOOR_PANEL_HEIGHT = 205.0
NAV_BRUSH_SIZE = 200.0           # NavMeshBoundsVolume'un varsayilan fircasi 200 cm'lik kuptur

# Gece, kapali hava: ay isigi cok zayif; sahneyi lambalar ve el feneri aydinlatir.
MOON_INTENSITY_LUX = 0.4
MOON_ROTATION = unreal.Rotator(0.0, -32.0, 60.0)     # (roll, pitch, yaw)
FOG_DENSITY = 0.06

EXISTING_LABELS = set()
EXISTING_ACTORS = {}
MOVED_LABELS = []
# Plan ile harita arasinda bu kadar fark (cm ya da derece) esit sayilir.
TRANSFORM_TOLERANCE = 0.5
ADDED_LABELS = []


def log(message):
    unreal.log("[EGE build_depot_map] " + message)


def warn(message):
    unreal.log_warning("[EGE build_depot_map] " + message)


def set_property(target, name, value):
    """Bir ozelligi ayarlar; ad farkliysa haritayi bozmadan uyarir."""
    try:
        target.set_editor_property(name, value)
        return True
    except Exception as error:  # pylint: disable=broad-except
        warn("ozellik ayarlanamadi: %s.%s (%s)" % (type(target).__name__, name, error))
        return False


def angle_delta(a, b):
    """Iki aci arasindaki en kisa fark (derece)."""
    return abs(((a - b + 180.0) % 360.0) - 180.0)


def sync_transform(label, location, rotation):
    """Var olan aktorun konumu ya da donusu plandan farkliysa plana getirir (plan degisince harita da degissin)."""
    actor = EXISTING_ACTORS.get(label)
    if actor is None:
        return
    current_location = actor.get_actor_location()
    current_rotation = actor.get_actor_rotation()
    moved = (abs(current_location.x - location.x) > TRANSFORM_TOLERANCE
             or abs(current_location.y - location.y) > TRANSFORM_TOLERANCE
             or abs(current_location.z - location.z) > TRANSFORM_TOLERANCE
             or angle_delta(current_rotation.roll, rotation.roll) > TRANSFORM_TOLERANCE
             or angle_delta(current_rotation.pitch, rotation.pitch) > TRANSFORM_TOLERANCE
             or angle_delta(current_rotation.yaw, rotation.yaw) > TRANSFORM_TOLERANCE)
    if moved:
        actor.set_actor_location_and_rotation(location, rotation, False, True)
        MOVED_LABELS.append(label)


def spawn(actor_subsystem, actor_class, label, location, rotation=None):
    """Etiket haritada yoksa aktoru olusturur; varsa konumunu plana esitler. Her iki durumda aktoru dondurur.

    Cagiran, ozellikleri her seferinde yeniden uygular: plan ya da uretici degisince var olan harita da guncellenir.
    """
    rotation = rotation if rotation is not None else unreal.Rotator(0.0, 0.0, 0.0)
    if label in EXISTING_LABELS:
        sync_transform(label, location, rotation)
        return EXISTING_ACTORS.get(label)
    actor = actor_subsystem.spawn_actor_from_class(actor_class, location, rotation)
    if actor is None:
        raise RuntimeError("aktor olusturulamadi: " + label)
    actor.set_actor_label(label)
    EXISTING_LABELS.add(label)
    ADDED_LABELS.append(label)
    return actor


def load_classes():
    classes = {}
    for kind, path in CLASS_PATHS.items():
        loaded = unreal.load_class(None, path)
        if loaded is None:
            raise RuntimeError("sinif yuklenemedi (proje derlendi mi?): " + path)
        classes[kind] = loaded
    return classes


def enum_member(enum_type_name, member):
    enum_type = getattr(unreal, enum_type_name, None)
    value = getattr(enum_type, member, None) if enum_type is not None else None
    if value is None:
        warn("enum bulunamadi: unreal.%s.%s" % (enum_type_name, member))
    return value


def spawn_item(actor_subsystem, classes, item):
    kind = item["kind"]
    location = unreal.Vector(*item["location"])
    rotation = unreal.Rotator(*item["rotation"]) if "rotation" in item else None

    if kind == "start":
        spawn(actor_subsystem, unreal.PlayerStart, item["label"], location, rotation)
        return

    if kind == "navbounds":
        volume = spawn(actor_subsystem, unreal.NavMeshBoundsVolume, item["label"], location)
        if volume is not None:
            size = item["size"]
            volume.set_actor_scale3d(unreal.Vector(size[0] / NAV_BRUSH_SIZE, size[1] / NAV_BRUSH_SIZE, size[2] / NAV_BRUSH_SIZE))
        return

    actor = spawn(actor_subsystem, classes[kind], item["label"], location, rotation)
    if actor is None:
        return

    if kind in ("block", "glass"):
        set_property(actor, "block_size", unreal.Vector(*item["size"]))
        if kind == "block":
            surface = enum_member("PhysicalSurface", "SURFACE_TYPE%d" % item["surface"])
            if surface is not None:
                set_property(actor, "surface", surface)
            if "tint" in item:
                set_property(actor, "override_tint", True)
                set_property(actor, "tint_override", unreal.LinearColor(item["tint"][0], item["tint"][1], item["tint"][2], 1.0))
    elif kind == "door":
        set_property(actor, "door_width", item["width"])
        set_property(actor, "door_height", DOOR_PANEL_HEIGHT)
        set_property(actor, "locked", item["locked"])
    elif kind == "light":
        set_property(actor, "circuit", item["circuit"])
        set_property(actor, "intensity", item["intensity"])
        set_property(actor, "attenuation_radius", item["radius"])
        set_property(actor, "cast_shadows", item["shadows"])
        if "color" in item:
            set_property(actor, "light_color", unreal.LinearColor(item["color"][0], item["color"][1], item["color"][2], 1.0))
    elif kind == "breaker":
        set_property(actor, "circuit", item["circuit"])
    elif kind == "zone":
        zone_type = enum_member("EGEMissionZoneType", item["zone"])
        if zone_type is not None:
            set_property(actor, "zone_type", zone_type)
        set_property(actor, "half_extent", unreal.Vector(*item["half_extent"]))
    elif kind == "ambience":
        set_property(actor, "rain_intensity", item["rain"])


def build_atmosphere(actor_subsystem):
    moon = spawn(actor_subsystem, unreal.DirectionalLight, "Moon", unreal.Vector(0.0, 0.0, 2000.0), MOON_ROTATION)
    moon_component = moon.get_component_by_class(unreal.DirectionalLightComponent) if moon is not None else None
    if moon_component is not None:
        moon_component.set_mobility(unreal.ComponentMobility.MOVABLE)
        set_property(moon_component, "intensity", MOON_INTENSITY_LUX)
        set_property(moon_component, "atmosphere_sun_light", True)

    sky_light = spawn(actor_subsystem, unreal.SkyLight, "SkyLight", unreal.Vector(0.0, 0.0, 2200.0))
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

    volume = spawn(actor_subsystem, unreal.PostProcessVolume, "PPV_Global", unreal.Vector(0.0, 0.0, 0.0))
    if volume is not None:
        set_property(volume, "unbound", True)


def build_map():
    level_subsystem = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actor_subsystem = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    classes = load_classes()

    EXISTING_LABELS.clear()
    EXISTING_ACTORS.clear()
    del ADDED_LABELS[:]
    del MOVED_LABELS[:]

    if unreal.EditorAssetLibrary.does_asset_exist(MAP_PATH):
        if not level_subsystem.load_level(MAP_PATH):
            raise RuntimeError("harita acilamadi: " + MAP_PATH)
        for actor in actor_subsystem.get_all_level_actors():
            EXISTING_LABELS.add(actor.get_actor_label())
            EXISTING_ACTORS[actor.get_actor_label()] = actor
        log("harita var, eksik aktorler eklenecek (%d aktor bulundu)" % len(EXISTING_LABELS))
    elif not level_subsystem.new_level(MAP_PATH):
        raise RuntimeError("harita olusturulamadi: " + MAP_PATH)

    items = depot_plan.plan()
    for item in items:
        spawn_item(actor_subsystem, classes, item)
    build_atmosphere(actor_subsystem)

    if MOVED_LABELS:
        log("plana esitlenen aktorler: %s" % ", ".join(MOVED_LABELS))

    if not level_subsystem.save_current_level():
        raise RuntimeError("harita kaydedilemedi: " + MAP_PATH)

    log("harita kaydedildi: %d aktor eklendi (plan %d oge): %s" % (len(ADDED_LABELS), len(items), MAP_PATH))


def build():
    """build_content.py tarafindan cagrilir. Hata durumunda istisna firlatir."""
    build_map()
