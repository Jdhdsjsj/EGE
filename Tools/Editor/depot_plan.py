# -*- coding: utf-8 -*-
"""
EGE Bodycam - "Terk Edilmis Liman Deposu ve Idari Bina" haritasinin plani.

Bu modul Unreal'a bagli degildir: haritayi bir liste olarak tarif eder (plan()), build_depot_map.py
listeyi editorde aktorlere cevirir. Plan tek basina da calistirilip sinanabilir.

Olculer santimetredir. Zemin ust yuzeyi z = 0. Arazi 80 x 80 m, merkez (0, 0).
    - Giris kapisi guney cephede (y = -3900).
    - Depo: kuzey-bati. Idari bina: guney-dogu; bodrum (-300), zemin kat (0), ust kat (300).
    - Avlu: yagmur altinda, konteynerler ve su birikintileri.

Her oge bir sozluktur: kind, label, location, size / rotation ve turune ozel alanlar.
Metinler ASCII'dir.
"""

import math

# Yuzey turleri: Config/DefaultEngine.ini ve Source/EGEBodycam/Core/EGECollision.h ile ayni siradadir.
CONCRETE, DRYWALL, WOOD, METAL_THIN, METAL_THICK, METAL_GRATE, GLASS = 1, 2, 3, 4, 5, 6, 7
WET_CONCRETE, WATER = 9, 12

SITE_HALF = 4000.0
SLAB = 20.0                    # Doseme kalinligi
STOREY = 300.0                 # Kat yuksekligi (doseme ustunden doseme ustune)
EXTERIOR_WALL = 20.0
PARTITION = 12.0
DOOR_WIDTH = 110.0
DOOR_HEIGHT = 210.0
CHARACTER_HALF_HEIGHT = 90.0   # Karakterler zemin + bu yukseklikte dogar

# Idari bina
ADMIN_X0, ADMIN_X1 = 1000.0, 3000.0
ADMIN_Y0, ADMIN_Y1 = -3000.0, -1800.0
CORRIDOR_Y0, CORRIDOR_Y1 = -2300.0, -2020.0      # Koridor: guney odalari ile kuzey seridi arasinda
STRIP_Y0, STRIP_Y1 = -2010.0, -1820.0            # Kuzey seridi: merdivenler
ROOM_SPLITS = (1650.0, 2350.0)                   # Guney odalarini ayiran bolmeler (x)
UP_STAIR_X0, UP_STAIR_X1 = 1400.0, 1920.0        # Zemin -> ust kat (dogru +X'e yukselir)
DOWN_STAIR_X0, DOWN_STAIR_X1 = 2200.0, 2720.0    # Zemin -> bodrum (+X'e dogru alcalir); dogu duvarina 2.7 m sahanlik kalir

# Depo
DEPOT_X0, DEPOT_X1 = -3000.0, 500.0
DEPOT_Y0, DEPOT_Y1 = 0.0, 3000.0
DEPOT_HEIGHT = 700.0
DEPOT_WALL = 30.0

GATE_X = -500.0
GATE_WIDTH = 600.0
FENCE_HEIGHT = 250.0


# Devre basina isik rengi (dogrusal RGB): avluda sodyum buharli lamba, depoda soguk beyaz, idari binada floresan.
LIGHT_COLORS = {
    "Yard": (1.0, 0.58, 0.26),
    "Depot": (0.78, 0.88, 1.0),
    "Admin": (0.84, 1.0, 0.88),
}
LIGHT_COLOR_DEFAULT = (1.0, 0.93, 0.8)

# Konteyner boyalari (dogrusal RGB): pas kirmizisi, lacivert, koyu yesil, sari-turuncu.
CONTAINER_TINTS = [(0.30, 0.07, 0.04), (0.04, 0.10, 0.22), (0.05, 0.16, 0.09), (0.42, 0.24, 0.04)]

class Plan(object):
    def __init__(self):
        self.items = []

    def add(self, kind, label, location, **fields):
        item = {"kind": kind, "label": label, "location": tuple(float(v) for v in location)}
        item.update(fields)
        self.items.append(item)
        return item

    def block(self, label, x0, x1, y0, y1, z0, z1, surface):
        """Eksenlere hizali kutu: iki kose ile verilir."""
        self.add("block", label, ((x0 + x1) / 2.0, (y0 + y1) / 2.0, (z0 + z1) / 2.0),
                 size=(abs(x1 - x0), abs(y1 - y0), abs(z1 - z0)), surface=surface)

    def slab(self, label, x0, x1, y0, y1, z_top, surface, hole=None):
        """Doseme. hole = (hx0, hx1, hy0, hy1) verilirse o dikdortgen bos birakilir."""
        z0 = z_top - SLAB
        if hole is None:
            self.block(label, x0, x1, y0, y1, z0, z_top, surface)
            return
        hx0, hx1, hy0, hy1 = hole
        pieces = [(x0, hx0, y0, y1), (hx1, x1, y0, y1), (hx0, hx1, y0, hy0), (hx0, hx1, hy1, y1)]
        for index, (px0, px1, py0, py1) in enumerate(pieces):
            if px1 - px0 > 1.0 and py1 - py0 > 1.0:
                self.block("%s_%d" % (label, index), px0, px1, py0, py1, z0, z_top, surface)

    def wall(self, label, axis, fixed, start, end, z0, height, thickness, surface, openings=()):
        """
        Duvar. axis "x": X boyunca uzanir, y = fixed. axis "y": Y boyunca uzanir, x = fixed.
        openings: (merkez, genislik, alt, ust) listesi; alt ve ust duvarin tabanindan olculur.
        """
        half = thickness / 2.0

        def piece(name, a0, a1, b0, b1):
            if a1 - a0 < 1.0 or b1 - b0 < 1.0:
                return
            if axis == "x":
                self.block(name, a0, a1, fixed - half, fixed + half, b0, b1, surface)
            else:
                self.block(name, fixed - half, fixed + half, a0, a1, b0, b1, surface)

        cursor = start
        for index, (center, width, bottom, top) in enumerate(sorted(openings)):
            left, right = center - width / 2.0, center + width / 2.0
            piece("%s_S%d" % (label, index), cursor, left, z0, z0 + height)
            piece("%s_Sill%d" % (label, index), left, right, z0, z0 + bottom)
            piece("%s_Lintel%d" % (label, index), left, right, z0 + top, z0 + height)
            cursor = right
        piece("%s_End" % label, cursor, end, z0, z0 + height)

    def ramp(self, label, x_low, x_high, y0, y1, z_low, z_high, surface):
        """X boyunca yukselen (x_low'da alcak) egik doseme. x_high < x_low olabilir."""
        run, rise = x_high - x_low, z_high - z_low
        length = math.hypot(run, rise)
        pitch = math.degrees(math.atan2(rise, run))
        # Kutunun ust yuzeyi yurume yuzeyidir: merkez, yuzeyin altinda yarim kalinlik kadar kaydirilir.
        normal_x, normal_z = -rise / length, run / length
        if normal_z < 0.0:
            normal_x, normal_z = -normal_x, -normal_z
        center = ((x_low + x_high) / 2.0 - normal_x * SLAB / 2.0, (y0 + y1) / 2.0,
                  (z_low + z_high) / 2.0 - normal_z * SLAB / 2.0)
        self.add("block", label, center, size=(length, abs(y1 - y0), SLAB), surface=surface,
                 rotation=(0.0, pitch, 0.0), ramp=(x_low, x_high, y0, y1, z_low, z_high))

    def door(self, label, axis, fixed, center, z0, locked=False):
        """Duvardaki kapi. axis, duvarin uzandigi eksendir; mentese acikligin kucuk koordinatli kenarindadir."""
        if axis == "y":
            location, yaw = (fixed, center - DOOR_WIDTH / 2.0, z0), 0.0
        else:
            location, yaw = (center - DOOR_WIDTH / 2.0, fixed, z0), -90.0
        self.add("door", label, location, rotation=(0.0, 0.0, yaw), width=DOOR_WIDTH, locked=locked, axis=axis)

    def glass(self, label, axis, fixed, center, width, bottom, top):
        if axis == "x":
            size = (width, 2.0, top - bottom)
            location = (center, fixed, (bottom + top) / 2.0)
        else:
            size = (2.0, width, top - bottom)
            location = (fixed, center, (bottom + top) / 2.0)
        self.add("glass", label, location, size=size)

    def light(self, label, x, y, z_ceiling, circuit, shadows=True, intensity=700.0, radius=1100.0):
        self.add("light", label, (x, y, z_ceiling - 6.0), circuit=circuit, shadows=shadows,
                 intensity=intensity, radius=radius, color=LIGHT_COLORS.get(circuit, LIGHT_COLOR_DEFAULT))

    def character(self, kind, label, x, y, floor_z, yaw=0.0):
        self.add(kind, label, (x, y, floor_z + CHARACTER_HALF_HEIGHT), rotation=(0.0, 0.0, yaw))


def door_opening(center):
    return (center, DOOR_WIDTH, 0.0, DOOR_HEIGHT)


def window_opening(center, width=150.0):
    return (center, width, 100.0, 220.0)


def build_ground(p):
    """Zemin: idari binanin bodrumu icin bir delik birakilir."""
    p.slab("Ground", -SITE_HALF, SITE_HALF, -SITE_HALF, SITE_HALF, 0.0, WET_CONCRETE,
           hole=(ADMIN_X0, ADMIN_X1, ADMIN_Y0, ADMIN_Y1))

    # Cevre citi: guneyde giris kapisi boslugu.
    edge = SITE_HALF - 100.0
    gate = (GATE_X, GATE_WIDTH, 0.0, FENCE_HEIGHT)
    p.wall("Fence_South", "x", -edge, -edge, edge, 0.0, FENCE_HEIGHT, 10.0, METAL_THIN, [gate])
    p.wall("Fence_North", "x", edge, -edge, edge, 0.0, FENCE_HEIGHT, 10.0, METAL_THIN)
    p.wall("Fence_West", "y", -edge, -edge, edge, 0.0, FENCE_HEIGHT, 10.0, METAL_THIN)
    p.wall("Fence_East", "y", edge, -edge, edge, 0.0, FENCE_HEIGHT, 10.0, METAL_THIN)


def build_courtyard(p):
    # Konteynerler (6 x 2.5 x 2.6 m): avluda siper.
    containers = [(-1500.0, -2500.0, 0.0), (-200.0, -1500.0, 90.0), (-2400.0, -900.0, 0.0), (700.0, -700.0, 90.0)]
    for index, (x, y, yaw) in enumerate(containers):
        long_x = 600.0 if yaw == 0.0 else 250.0
        long_y = 250.0 if yaw == 0.0 else 600.0
        p.block("Container_%d" % index, x - long_x / 2.0, x + long_x / 2.0, y - long_y / 2.0, y + long_y / 2.0,
                0.0, 260.0, METAL_THIN)
        p.items[-1]["tint"] = CONTAINER_TINTS[index % len(CONTAINER_TINTS)]

    # Beton bariyerler.
    for index, (x, y) in enumerate([(-900.0, -3200.0), (300.0, -2900.0), (-1900.0, -1700.0)]):
        p.block("Barrier_%d" % index, x - 150.0, x + 150.0, y - 20.0, y + 20.0, 0.0, 90.0, CONCRETE)

    # Su birikintileri: zeminin hemen ustunde ince levhalar (adim sesi degisir).
    for index, (x, y) in enumerate([(-600.0, -2700.0), (400.0, -2000.0), (-1700.0, -300.0), (-2900.0, -2200.0), (800.0, 300.0)]):
        p.block("Puddle_%d" % index, x - 180.0, x + 180.0, y - 140.0, y + 140.0, 0.0, 1.0, WATER)

    # Avlu aydinlatmasi: direk ustunde, salteri olmayan devre.
    for index, (x, y) in enumerate([(-500.0, -3000.0), (-1200.0, -1200.0), (800.0, -1300.0)]):
        p.block("Pole_%d" % index, x - 6.0, x + 6.0, y - 6.0, y + 6.0, 0.0, 500.0, METAL_THICK)
        p.light("Yard_Light_%d" % index, x + 40.0, y, 500.0, "Yard", shadows=(index == 0), intensity=1600.0, radius=2200.0)


def build_depot(p):
    x0, x1, y0, y1, h, t = DEPOT_X0, DEPOT_X1, DEPOT_Y0, DEPOT_Y1, DEPOT_HEIGHT, DEPOT_WALL
    roll_door = (-1250.0, 500.0, 0.0, 400.0)
    side_door = door_opening(1500.0)

    p.wall("Depot_South", "x", y0, x0, x1, 0.0, h, t, CONCRETE, [roll_door])
    p.wall("Depot_North", "x", y1, x0, x1, 0.0, h, t, CONCRETE)
    p.wall("Depot_West", "y", x0, y0, y1, 0.0, h, t, CONCRETE)
    p.wall("Depot_East", "y", x1, y0, y1, 0.0, h, t, CONCRETE, [side_door])
    p.slab("Depot_Roof", x0 - t, x1 + t, y0 - t, y1 + t, h + SLAB, METAL_THIN)
    p.door("Depot_SideDoor", "y", x1, 1500.0, 0.0)

    # Raf siralari (sac) ve sandik yiginlari (ahsap).
    for index, y in enumerate([700.0, 1300.0, 1900.0, 2500.0]):
        p.block("Depot_Shelf_%d" % index, -2600.0, -1600.0, y - 60.0, y + 60.0, 0.0, 300.0, METAL_THIN)
    crates = [(-900.0, 600.0, 120.0), (-700.0, 1700.0, 160.0), (-200.0, 2500.0, 120.0), (100.0, 1100.0, 100.0), (-1300.0, 2300.0, 140.0)]
    for index, (x, y, height) in enumerate(crates):
        p.block("Depot_Crate_%d" % index, x - 70.0, x + 70.0, y - 70.0, y + 70.0, 0.0, height, WOOD)

    # Kose ofisi (alcipan): kapi ve cam.
    p.wall("Depot_Office_S", "x", 2200.0, -400.0, x1 - t / 2.0, 0.0, 280.0, PARTITION, DRYWALL, [window_opening(100.0, 200.0)])
    p.wall("Depot_Office_W", "y", -400.0, 2200.0, y1 - t / 2.0, 0.0, 280.0, PARTITION, DRYWALL, [door_opening(2600.0)])
    p.slab("Depot_Office_Roof", -410.0, x1 - t / 2.0, 2190.0, y1 - t / 2.0, 280.0 + SLAB, DRYWALL)
    p.glass("Depot_Office_Window", "x", 2200.0, 100.0, 200.0, 100.0, 220.0)
    p.door("Depot_Office_Door", "y", -400.0, 2600.0, 0.0)

    # Aydinlatma: "Depot" devresi; pano yan kapinin icinde.
    lights = [(-2200.0, 800.0), (-2200.0, 2200.0), (-900.0, 1500.0), (0.0, 600.0)]
    for index, (x, y) in enumerate(lights):
        p.light("Depot_Light_%d" % index, x, y, h, "Depot", shadows=(index in (0, 2)), intensity=1400.0, radius=1900.0)
    p.light("Depot_Office_Light", 50.0, 2600.0, 280.0, "Depot", shadows=False, intensity=500.0, radius=700.0)
    p.add("breaker", "Depot_Breaker", (x1 - t / 2.0 - 12.0, 1250.0, 140.0), circuit="Depot")


def build_admin_storey(p, name, z, with_exterior_openings):
    """Idari binanin bir kati: dis duvarlar, koridor duvari, oda bolmeleri."""
    x0, x1, y0, y1 = ADMIN_X0, ADMIN_X1, ADMIN_Y0, ADMIN_Y1
    room_centers = [(x0 + ROOM_SPLITS[0]) / 2.0, (ROOM_SPLITS[0] + ROOM_SPLITS[1]) / 2.0, (ROOM_SPLITS[1] + x1) / 2.0]

    south_openings = [window_opening(c) for c in room_centers] if with_exterior_openings else []
    west_openings = [door_opening(-2160.0)] if (with_exterior_openings and z == 0.0) else []
    p.wall("%s_South" % name, "x", y0, x0, x1, z, STOREY - SLAB, EXTERIOR_WALL, CONCRETE, south_openings)
    p.wall("%s_North" % name, "x", y1, x0, x1, z, STOREY - SLAB, EXTERIOR_WALL, CONCRETE)
    p.wall("%s_West" % name, "y", x0, y0, y1, z, STOREY - SLAB, EXTERIOR_WALL, CONCRETE, west_openings)
    p.wall("%s_East" % name, "y", x1, y0, y1, z, STOREY - SLAB, EXTERIOR_WALL, CONCRETE)

    if with_exterior_openings:
        for index, center in enumerate(room_centers):
            p.glass("%s_Window_%d" % (name, index), "x", y0, center, 150.0, z + 100.0, z + 220.0)

    # Koridorun guney duvari: her odaya bir kapi.
    p.wall("%s_Corridor" % name, "x", CORRIDOR_Y0, x0, x1, z, STOREY - SLAB, PARTITION, DRYWALL,
           [door_opening(c) for c in room_centers])
    for index, split in enumerate(ROOM_SPLITS):
        p.wall("%s_Partition_%d" % (name, index), "y", split, y0, CORRIDOR_Y0, z, STOREY - SLAB, PARTITION, DRYWALL)
    return room_centers


def build_admin(p):
    x0, x1, y0, y1 = ADMIN_X0, ADMIN_X1, ADMIN_Y0, ADMIN_Y1
    up_hole = (UP_STAIR_X0, UP_STAIR_X1, STRIP_Y0, STRIP_Y1)
    down_hole = (DOWN_STAIR_X0, DOWN_STAIR_X1, STRIP_Y0, STRIP_Y1)

    # --- Dosemeler ---
    p.slab("Admin_Basement_Floor", x0, x1, y0, y1, -STOREY, CONCRETE)
    p.slab("Admin_Ground_Floor", x0, x1, y0, y1, 0.0, CONCRETE, hole=down_hole)
    p.slab("Admin_Upper_Floor", x0, x1, y0, y1, STOREY, CONCRETE, hole=up_hole)
    p.slab("Admin_Roof", x0, x1, y0, y1, 2.0 * STOREY, CONCRETE)

    # --- Zemin kat ve ust kat ---
    ground_rooms = build_admin_storey(p, "Admin_G", 0.0, True)
    upper_rooms = build_admin_storey(p, "Admin_U", STOREY, True)

    # --- Bodrum: dis duvarlar ve bir bolme ---
    p.wall("Admin_B_South", "x", y0, x0, x1, -STOREY, STOREY - SLAB, EXTERIOR_WALL, CONCRETE)
    p.wall("Admin_B_North", "x", y1, x0, x1, -STOREY, STOREY - SLAB, EXTERIOR_WALL, CONCRETE)
    p.wall("Admin_B_West", "y", x0, y0, y1, -STOREY, STOREY - SLAB, EXTERIOR_WALL, CONCRETE)
    p.wall("Admin_B_East", "y", x1, y0, y1, -STOREY, STOREY - SLAB, EXTERIOR_WALL, CONCRETE)
    p.wall("Admin_B_Partition", "y", 1800.0, y0, y1, -STOREY, STOREY - SLAB, PARTITION, CONCRETE, [door_opening(-2500.0)])
    p.door("Admin_B_Door", "y", 1800.0, -2500.0, -STOREY, locked=True)

    # --- Merdivenler: kuzey seridinde, X boyunca ---
    # Zemin -> ust kat: x = 1400'de zeminden baslar, x = 1920'de ust kata varir.
    p.ramp("Admin_Stair_Up", UP_STAIR_X0, UP_STAIR_X1, STRIP_Y0, STRIP_Y1, 0.0, STOREY, CONCRETE)
    # Zemin -> bodrum: x = 2200'de zeminden baslar, x = 2720'de bodruma iner.
    p.ramp("Admin_Stair_Down", DOWN_STAIR_X1, DOWN_STAIR_X0, STRIP_Y0, STRIP_Y1, -STOREY, 0.0, CONCRETE)

    # Merdiven bosluklarinin koridor tarafi duvarla kapatilir (dusme olmasin).
    for name, z in (("G", 0.0), ("U", STOREY)):
        p.wall("Admin_%s_UpWell" % name, "x", STRIP_Y0 - PARTITION / 2.0, UP_STAIR_X0, UP_STAIR_X1, z, STOREY - SLAB, PARTITION, CONCRETE)
    p.wall("Admin_G_DownWell", "x", STRIP_Y0 - PARTITION / 2.0, DOWN_STAIR_X0, DOWN_STAIR_X1, 0.0, STOREY - SLAB, PARTITION, CONCRETE)
    # Zemin katta yukari merdivenin alti (x = 1920 ucu) ve ust katta merdiven boslugunun basi (x = 1400) kapatilir.
    p.wall("Admin_G_UpWell_End", "y", UP_STAIR_X1 + PARTITION / 2.0, STRIP_Y0 - PARTITION, STRIP_Y1, 0.0, STOREY - SLAB, PARTITION, CONCRETE)
    p.wall("Admin_U_UpWell_Start", "y", UP_STAIR_X0 - PARTITION / 2.0, STRIP_Y0 - PARTITION, STRIP_Y1, STOREY, STOREY - SLAB, PARTITION, CONCRETE)
    # Zemin katta bodrum merdiveni boslugunun alcak ucu (x = 2720) kapatilir.
    p.wall("Admin_G_DownWell_End", "y", DOWN_STAIR_X1 + PARTITION / 2.0, STRIP_Y0 - PARTITION, STRIP_Y1, 0.0, STOREY - SLAB, PARTITION, CONCRETE)

    # --- Kapilar ---
    p.door("Admin_Entrance", "y", x0, -2160.0, 0.0)
    for index, center in enumerate(ground_rooms):
        p.door("Admin_G_Door_%d" % index, "x", CORRIDOR_Y0, center, 0.0, locked=(index == 1))
    for index, center in enumerate(upper_rooms):
        p.door("Admin_U_Door_%d" % index, "x", CORRIDOR_Y0, center, STOREY, locked=(index == 2))

    # --- Aydinlatma: "Admin" devresi; salteri bodrumda ---
    for name, z, rooms in (("G", 0.0, ground_rooms), ("U", STOREY, upper_rooms)):
        ceiling = z + STOREY - SLAB
        for index, center in enumerate(rooms):
            p.light("Admin_%s_Room_Light_%d" % (name, index), center, -2650.0, ceiling, "Admin", shadows=True, intensity=600.0, radius=900.0)
        p.light("Admin_%s_Corridor_Light_A" % name, 1500.0, -2160.0, ceiling, "Admin", shadows=False, intensity=450.0, radius=900.0)
        p.light("Admin_%s_Corridor_Light_B" % name, 2500.0, -2160.0, ceiling, "Admin", shadows=False, intensity=450.0, radius=900.0)
    p.light("Admin_B_Light_A", 1400.0, -2400.0, -SLAB, "Admin", shadows=True, intensity=400.0, radius=900.0)
    p.light("Admin_B_Light_B", 2400.0, -2500.0, -SLAB, "Admin", shadows=False, intensity=400.0, radius=900.0)
    p.add("breaker", "Admin_Breaker", (x0 + EXTERIOR_WALL / 2.0 + 12.0, -2700.0, -STOREY + 140.0), circuit="Admin")

    # Bodrumda depolanan sandiklar.
    for index, (x, y) in enumerate([(2200.0, -2800.0), (2600.0, -2300.0), (1300.0, -2100.0)]):
        p.block("Admin_B_Crate_%d" % index, x - 60.0, x + 60.0, y - 60.0, y + 60.0, -STOREY, -STOREY + 110.0, WOOD)


def build_actors(p):
    # Oyuncu giris kapisinin hemen icinde, kuzeye (+Y) bakar.
    p.add("start", "PlayerStart", (GATE_X, -3650.0, CHARACTER_HALF_HEIGHT + 10.0), rotation=(0.0, 0.0, 90.0))

    # Gorev bolgeleri: cikis giris kapisinda; binalarin girislerinde iki giris esigi.
    p.add("zone", "Zone_Extraction", (GATE_X, -3650.0, 150.0), zone="EXTRACTION", half_extent=(350.0, 220.0, 200.0))
    p.add("zone", "Zone_Entry_Depot", (-1250.0, 250.0, 200.0), zone="ENTRY", half_extent=(300.0, 250.0, 200.0))
    p.add("zone", "Zone_Entry_Admin", (ADMIN_X0 + 150.0, -2160.0, 150.0), zone="ENTRY", half_extent=(150.0, 130.0, 150.0))

    # Supheliler.
    enemies = [
        ("Enemy_Depot_A", -2100.0, 1600.0, 0.0, -90.0),
        ("Enemy_Depot_B", -500.0, 2100.0, 0.0, -90.0),
        ("Enemy_Depot_Office", 150.0, 2700.0, 0.0, 180.0),
        # Avlu nobetcisi kapiya sirtini donuk durur: oyuncu isikli giris noktasinda gorus konisinin disinda baslar.
        ("Enemy_Yard", 1100.0, -900.0, 0.0, 45.0),
        ("Enemy_Admin_G_Room", 2000.0, -2700.0, 0.0, 90.0),
        ("Enemy_Admin_G_Corridor", 2650.0, -2160.0, 0.0, 180.0),
        ("Enemy_Admin_U_Guard", 2600.0, -2650.0, STOREY, 180.0),
        ("Enemy_Admin_U_Room", 1300.0, -2700.0, STOREY, 90.0),
        ("Enemy_Admin_Basement", 1450.0, -2500.0, -STOREY, 0.0),
    ]
    for label, x, y, floor_z, yaw in enemies:
        p.character("enemy", label, x, y, floor_z, yaw)

    # Rehine: ust kat, dogu odasi.
    p.character("hostage", "Hostage", 2850.0, -2850.0, STOREY, 180.0)

    p.add("ambience", "Ambience", (0.0, 0.0, 300.0), rain=0.7)
    p.add("navbounds", "NavBounds", (0.0, 0.0, 250.0), size=(2.0 * SITE_HALF, 2.0 * SITE_HALF, 1500.0))


def plan():
    """Haritanin butun ogelerini dondurur."""
    p = Plan()
    build_ground(p)
    build_courtyard(p)
    build_depot(p)
    build_admin(p)
    build_actors(p)
    return p.items


if __name__ == "__main__":
    counts = {}
    for entry in plan():
        counts[entry["kind"]] = counts.get(entry["kind"], 0) + 1
    print(counts)
