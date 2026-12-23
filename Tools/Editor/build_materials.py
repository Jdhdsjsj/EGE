# -*- coding: utf-8 -*-
"""
EGE Bodycam - kodla uretilen basit materyaller.

Tek basina calistirilmaz; Tools/Editor/build_content.py bu modulun build() islevini cagirir.

    M_Glass   Kirilabilir pencere cami: saydam, hafif yesil-mavi. AEGEGlassPane bunu kullanir
              (Project Settings > Game > EGE Environment > Glass Material).

    M_Surface Yapi bloklarinin materyali: doku kullanmaz; dunya uzayinda iki olcekte gurultuyle renk ve
              puruzluluk uretir. Parametreleri (Tint, RoughnessMin, RoughnessMax, Metallic, MacroScale, FineScale,
              MacroContrast, FineContrast) AEGESurfaceBlock yuzey turune gore calisma aninda ayarlar.

Var olan asset'e dokunmaz. Metinler ASCII'dir.
"""

import unreal

MATERIAL_FOLDER = "/Game/EGE/Materials"
GLASS_NAME = "M_Glass"
GLASS_PATH = MATERIAL_FOLDER + "/" + GLASS_NAME

GLASS_COLOR = unreal.LinearColor(0.55, 0.7, 0.74, 1.0)
GLASS_OPACITY = 0.2
GLASS_ROUGHNESS = 0.08

SURFACE_NAME = "M_Surface"
SURFACE_PATH = MATERIAL_FOLDER + "/" + SURFACE_NAME
# Parametre adlari ve varsayilanlari; adlar AEGESurfaceBlock::ApplySurfaceLook ile ayni olmalidir.
SURFACE_SCALARS = [
    ("RoughnessMin", 0.75), ("RoughnessMax", 0.95), ("Metallic", 0.0),
    ("MacroScale", 0.004), ("FineScale", 0.08), ("MacroContrast", 0.35), ("FineContrast", 0.15),
]
SURFACE_TINT = unreal.LinearColor(0.38, 0.37, 0.35, 1.0)
# Gurultu katman sayisi: iri lekeler icin 3, ince doku icin 2.
MACRO_NOISE_LEVELS = 3
FINE_NOISE_LEVELS = 2

NODE_X = -400
NODE_SPACING = 160


def log(message):
    unreal.log("[EGE build_materials] " + message)

def recompile_if_possible(library, material):
    """Materyali derler; render yoksa (-nullrhi) derlemeyi atlar.

    UE 5.9, render'siz editorde recompile_material cagrisini RuntimeError ile reddediyor. Dugum grafigi yine de
    kaydedilir; shader'lar materyal gercek bir render ile ilk yuklendiginde (editor ya da cook) derlenir.
    """
    try:
        library.recompile_material(material)
    except RuntimeError as error:
        log("materyal simdi derlenmedi (render yok), ilk yuklemede derlenecek: %s" % error)



def build_glass():
    if unreal.EditorAssetLibrary.does_asset_exist(GLASS_PATH):
        log("materyal zaten var, dokunulmadi: " + GLASS_PATH)
        return

    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    material = asset_tools.create_asset(GLASS_NAME, MATERIAL_FOLDER, unreal.Material, unreal.MaterialFactoryNew())
    if material is None:
        raise RuntimeError("materyal olusturulamadi: " + GLASS_PATH)

    material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    material.set_editor_property("two_sided", True)

    library = unreal.MaterialEditingLibrary

    color = library.create_material_expression(material, unreal.MaterialExpressionConstant3Vector, NODE_X, 0)
    color.set_editor_property("constant", GLASS_COLOR)
    library.connect_material_property(color, "", unreal.MaterialProperty.MP_BASE_COLOR)

    opacity = library.create_material_expression(material, unreal.MaterialExpressionConstant, NODE_X, NODE_SPACING)
    opacity.set_editor_property("r", GLASS_OPACITY)
    library.connect_material_property(opacity, "", unreal.MaterialProperty.MP_OPACITY)

    roughness = library.create_material_expression(material, unreal.MaterialExpressionConstant, NODE_X, 2 * NODE_SPACING)
    roughness.set_editor_property("r", GLASS_ROUGHNESS)
    library.connect_material_property(roughness, "", unreal.MaterialProperty.MP_ROUGHNESS)

    recompile_if_possible(library, material)
    if not unreal.EditorAssetLibrary.save_asset(GLASS_PATH, only_if_is_dirty=False):
        raise RuntimeError("materyal kaydedilemedi: " + GLASS_PATH)

    log("materyal olusturuldu: " + GLASS_PATH)


def connect(library, source, output_name, target, input_name):
    if not library.connect_material_expressions(source, output_name, target, input_name):
        raise RuntimeError("baglanti kurulamadi: %s -> %s.%s" % (type(source).__name__, type(target).__name__, input_name))


def make_noise(library, material, position, levels, x, y):
    noise = library.create_material_expression(material, unreal.MaterialExpressionNoise, x, y)
    for name, value in (("levels", levels), ("output_min", 0.0), ("output_max", 1.0), ("turbulence", False)):
        try:
            noise.set_editor_property(name, value)
        except Exception as error:  # pylint: disable=broad-except
            log("gurultu ozelligi ayarlanamadi: %s (%s)" % (name, error))
    connect(library, position, "", noise, "Position")
    return noise


def make_shade(library, material, contrast, noise, x, y):
    """lerp(1 - contrast, 1, noise): desen rengi en fazla 'contrast' kadar koyulastirir."""
    floor = library.create_material_expression(material, unreal.MaterialExpressionOneMinus, x, y)
    connect(library, contrast, "", floor, "")
    one = library.create_material_expression(material, unreal.MaterialExpressionConstant, x, y + 80)
    one.set_editor_property("r", 1.0)
    shade = library.create_material_expression(material, unreal.MaterialExpressionLinearInterpolate, x + 200, y)
    connect(library, floor, "", shade, "A")
    connect(library, one, "", shade, "B")
    connect(library, noise, "", shade, "Alpha")
    return shade


def build_surface():
    if unreal.EditorAssetLibrary.does_asset_exist(SURFACE_PATH):
        log("materyal zaten var, dokunulmadi: " + SURFACE_PATH)
        return

    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    material = asset_tools.create_asset(SURFACE_NAME, MATERIAL_FOLDER, unreal.Material, unreal.MaterialFactoryNew())
    if material is None:
        raise RuntimeError("materyal olusturulamadi: " + SURFACE_PATH)

    library = unreal.MaterialEditingLibrary
    column = [-1400, -1150, -900, -650, -400]

    scalars = {}
    for index, (name, default) in enumerate(SURFACE_SCALARS):
        node = library.create_material_expression(material, unreal.MaterialExpressionScalarParameter, column[0], index * NODE_SPACING)
        node.set_editor_property("parameter_name", name)
        node.set_editor_property("default_value", default)
        scalars[name] = node

    tint = library.create_material_expression(material, unreal.MaterialExpressionVectorParameter, column[0], -NODE_SPACING)
    tint.set_editor_property("parameter_name", "Tint")
    tint.set_editor_property("default_value", SURFACE_TINT)

    world = library.create_material_expression(material, unreal.MaterialExpressionWorldPosition, column[0], -2 * NODE_SPACING)

    macro_position = library.create_material_expression(material, unreal.MaterialExpressionMultiply, column[1], -2 * NODE_SPACING)
    connect(library, world, "", macro_position, "A")
    connect(library, scalars["MacroScale"], "", macro_position, "B")
    fine_position = library.create_material_expression(material, unreal.MaterialExpressionMultiply, column[1], -NODE_SPACING)
    connect(library, world, "", fine_position, "A")
    connect(library, scalars["FineScale"], "", fine_position, "B")

    macro_noise = make_noise(library, material, macro_position, MACRO_NOISE_LEVELS, column[2], -2 * NODE_SPACING)
    fine_noise = make_noise(library, material, fine_position, FINE_NOISE_LEVELS, column[2], -NODE_SPACING)

    macro_shade = make_shade(library, material, scalars["MacroContrast"], macro_noise, column[3], -2 * NODE_SPACING)
    fine_shade = make_shade(library, material, scalars["FineContrast"], fine_noise, column[3], 0)

    shaded = library.create_material_expression(material, unreal.MaterialExpressionMultiply, column[4], -2 * NODE_SPACING)
    connect(library, tint, "", shaded, "A")
    connect(library, macro_shade, "", shaded, "B")
    color = library.create_material_expression(material, unreal.MaterialExpressionMultiply, column[4], -NODE_SPACING)
    connect(library, shaded, "", color, "A")
    connect(library, fine_shade, "", color, "B")
    if not library.connect_material_property(color, "", unreal.MaterialProperty.MP_BASE_COLOR):
        raise RuntimeError("Base Color baglanamadi")

    roughness = library.create_material_expression(material, unreal.MaterialExpressionLinearInterpolate, column[4], NODE_SPACING)
    connect(library, scalars["RoughnessMin"], "", roughness, "A")
    connect(library, scalars["RoughnessMax"], "", roughness, "B")
    connect(library, macro_noise, "", roughness, "Alpha")
    if not library.connect_material_property(roughness, "", unreal.MaterialProperty.MP_ROUGHNESS):
        raise RuntimeError("Roughness baglanamadi")

    if not library.connect_material_property(scalars["Metallic"], "", unreal.MaterialProperty.MP_METALLIC):
        raise RuntimeError("Metallic baglanamadi")

    recompile_if_possible(library, material)
    if not unreal.EditorAssetLibrary.save_asset(SURFACE_PATH, only_if_is_dirty=False):
        raise RuntimeError("materyal kaydedilemedi: " + SURFACE_PATH)

    log("materyal olusturuldu: " + SURFACE_PATH)


def build():
    """build_content.py tarafindan cagrilir. Hata durumunda istisna firlatir."""
    build_glass()
    build_surface()
