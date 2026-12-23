# -*- coding: utf-8 -*-
"""
EGE Bodycam - lens post-process materyalini (M_BodycamLens) editorde elle dugum baglamadan uretir.

Tek basina calistirilmaz; Tools/Editor/build_content.py bu modulun build() islevini cagirir.

Uretilen grafik:

    ScreenPosition.ViewportUV ----+
    SceneTexture(PostProcessInput0): Color, Size, InvSize --+
    Time ----------------------------+                      |
    EyeAdaptation -------------------+--> Custom (HLSL) --> Emissive Color
    11 skaler parametre -------------+

Custom dugumu /Project/EGEBodycamLens.ush dosyasini icerir (proje kokundeki Shaders klasoru)
ve EGE_BodycamLens islevini cagirir. Parametre adlari ve varsayilanlari
Source/EGEBodycam/Camera/EGEBodycamComponent.h ve .cpp ile birebir ayni olmalidir.

Materyal zaten varsa dokunmaz. Yeniden uretmek icin asset'i silip tekrar calistir.
"""

import unreal

MATERIAL_NAME = "M_BodycamLens"
MATERIAL_FOLDER = "/Game/EGE/Camera"
MATERIAL_PATH = MATERIAL_FOLDER + "/" + MATERIAL_NAME
SHADER_INCLUDE = "/Project/EGEBodycamLens.ush"

# (parametre adi, varsayilan). Sira, HLSL tarafindaki LensA / LensB / LensC paketlemesini belirler.
SCALAR_PARAMETERS = [
    ("DistortionStrength", 0.34),
    ("DistortionZoom", 1.0),
    ("ChromaticAberration", 0.006),
    ("SharpenAmount", 0.45),
    ("VignetteIntensity", 0.3),
    ("VignetteFalloff", 2.6),
    ("GrainIntensity", 0.02),
    ("GrainLowLightBoost", 4.5),
    ("GrainBrightEV", 9.0),
    ("GrainDarkEV", 2.0),
    ("GrainSizePixels", 1.5),
]

CUSTOM_CODE = (
    "float4 LensA = float4(DistortionStrength, DistortionZoom, ChromaticAberration, SharpenAmount);\n"
    "float4 LensB = float4(VignetteIntensity, VignetteFalloff, GrainIntensity, GrainLowLightBoost);\n"
    "float4 LensC = float4(GrainBrightEV, GrainDarkEV, GrainSizePixels, 0.0);\n"
    "float3 Lens = EGE_BodycamLens(ViewportUV, ViewSize, InvViewSize, Time, Exposure, LensA, LensB, LensC);\n"
    # SceneColor girdisi, PostProcessInput0 dokusunun materyale baglanmasini garanti eder.
    "return Lens + SceneColor.rgb * 0.0;"
)

# Dugumlerin grafikteki yerlesimi (yalnizca okunabilirlik icin).
COLUMN_INPUTS = -900
COLUMN_CUSTOM = -300
ROW_HEIGHT = 90


def log(message):
    unreal.log("[EGE build_lens_material] " + message)

def recompile_if_possible(library, material):
    """Materyali derler; render yoksa (-nullrhi) derlemeyi atlar.

    UE 5.9, render'siz editorde recompile_material cagrisini RuntimeError ile reddediyor. Dugum grafigi yine de
    kaydedilir; shader'lar materyal gercek bir render ile ilk yuklendiginde (editor ya da cook) derlenir.
    """
    try:
        library.recompile_material(material)
    except RuntimeError as error:
        log("materyal simdi derlenmedi (render yok), ilk yuklemede derlenecek: %s" % error)



def enum_value(enum_type, *names):
    """Motor surumune gore adi degisen enum degerlerinden ilk bulunani dondurur."""
    for name in names:
        if hasattr(enum_type, name):
            return getattr(enum_type, name)
    raise RuntimeError("enum degeri bulunamadi: %s %s" % (enum_type.__name__, names))


def make_custom_input(name):
    custom_input = unreal.CustomInput()
    custom_input.set_editor_property("input_name", name)
    return custom_input


def build_material():
    if unreal.EditorAssetLibrary.does_asset_exist(MATERIAL_PATH):
        log("materyal zaten var, dokunulmadi: " + MATERIAL_PATH)
        return

    library = unreal.MaterialEditingLibrary
    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()

    material = asset_tools.create_asset(MATERIAL_NAME, MATERIAL_FOLDER, unreal.Material, unreal.MaterialFactoryNew())
    if material is None:
        raise RuntimeError("materyal olusturulamadi: " + MATERIAL_PATH)

    material.set_editor_property("material_domain", unreal.MaterialDomain.MD_POST_PROCESS)
    # Lens, ton eslemeden sonra, son goruntunun ustunde calisir (sensor ve kodlayici kusurlari gibi).
    material.set_editor_property(
        "blendable_location",
        enum_value(unreal.BlendableLocation, "BL_SCENE_COLOR_AFTER_TONEMAPPING", "BL_AFTER_TONEMAPPING"))

    # --- Girdi dugumleri ---
    row = 0

    def place(expression_class):
        nonlocal row
        expression = library.create_material_expression(material, expression_class, COLUMN_INPUTS, row * ROW_HEIGHT)
        row += 1
        return expression

    screen_position = place(unreal.MaterialExpressionScreenPosition)
    scene_texture = place(unreal.MaterialExpressionSceneTexture)
    scene_texture.set_editor_property("scene_texture_id", unreal.SceneTextureId.PPI_POST_PROCESS_INPUT0)
    time = place(unreal.MaterialExpressionTime)
    eye_adaptation = place(unreal.MaterialExpressionEyeAdaptation)

    scalars = []
    for name, default in SCALAR_PARAMETERS:
        parameter = place(unreal.MaterialExpressionScalarParameter)
        parameter.set_editor_property("parameter_name", name)
        parameter.set_editor_property("default_value", default)
        scalars.append((name, parameter))

    # --- Custom (HLSL) dugumu ---
    custom = library.create_material_expression(material, unreal.MaterialExpressionCustom, COLUMN_CUSTOM, 0)
    custom.set_editor_property("description", "EGE Bodycam Lens")
    custom.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    custom.set_editor_property("include_file_paths", [SHADER_INCLUDE])

    # (girdi adi, kaynak dugum, kaynak cikis adi). Bos cikis adi = dugumun ilk cikisi.
    connections = [
        ("ViewportUV", screen_position, "ViewportUV"),
        ("SceneColor", scene_texture, "Color"),
        ("ViewSize", scene_texture, "Size"),
        ("InvViewSize", scene_texture, "InvSize"),
        ("Time", time, ""),
        ("Exposure", eye_adaptation, ""),
    ]
    connections += [(name, parameter, "") for name, parameter in scalars]

    custom.set_editor_property("inputs", [make_custom_input(name) for name, _, _ in connections])
    custom.set_editor_property("code", CUSTOM_CODE)

    for input_name, source, output_name in connections:
        if not library.connect_material_expressions(source, output_name, custom, input_name):
            raise RuntimeError("baglanti kurulamadi: %s -> Custom.%s" % (type(source).__name__, input_name))

    if not library.connect_material_property(custom, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR):
        raise RuntimeError("Custom dugumu Emissive Color'a baglanamadi")

    library.layout_material_expressions(material)
    recompile_if_possible(library, material)

    if not unreal.EditorAssetLibrary.save_asset(MATERIAL_PATH, only_if_is_dirty=False):
        raise RuntimeError("materyal kaydedilemedi: " + MATERIAL_PATH)

    log("materyal olusturuldu ve kaydedildi: " + MATERIAL_PATH)


def build():
    """build_content.py tarafindan cagrilir. Hata durumunda istisna firlatir."""
    build_material()
