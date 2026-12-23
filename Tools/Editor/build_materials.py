# -*- coding: utf-8 -*-
"""
EGE Bodycam - kodla uretilen basit materyaller.

Tek basina calistirilmaz; Tools/Editor/build_content.py bu modulun build() islevini cagirir.

    M_Glass   Kirilabilir pencere cami: saydam, hafif yesil-mavi. AEGEGlassPane bunu kullanir
              (Project Settings > Game > EGE Environment > Glass Material).

Var olan asset'e dokunmaz. Metinler ASCII'dir.
"""

import unreal

MATERIAL_FOLDER = "/Game/EGE/Materials"
GLASS_NAME = "M_Glass"
GLASS_PATH = MATERIAL_FOLDER + "/" + GLASS_NAME

GLASS_COLOR = unreal.LinearColor(0.55, 0.7, 0.74, 1.0)
GLASS_OPACITY = 0.2
GLASS_ROUGHNESS = 0.08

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


def build():
    """build_content.py tarafindan cagrilir. Hata durumunda istisna firlatir."""
    build_glass()
