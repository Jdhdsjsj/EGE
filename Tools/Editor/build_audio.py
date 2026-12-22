# -*- coding: utf-8 -*-
"""
EGE Bodycam - yer tutucu sesleri sentezler ve SoundWave asset'i olarak ice aktarir.

Tek basina calistirilmaz; Tools/Editor/build_content.py bu modulun build() islevini cagirir.

    1. ege_synth.py butun sesleri <proje>/Saved/EGE/AudioSource altina WAV olarak yazar.
    2. Content/EGE/Audio altinda bulunmayanlar SoundWave olarak ice aktarilir.
    3. Dongu sesleri (yagmur, cinlama) "looping" olarak isaretlenir.

Var olan asset'e dokunmaz: bir sesi gercek kayitla degistirdiysen ustune yazilmaz.
Metinler ASCII'dir.
"""

import os

import unreal

import ege_synth

DESTINATION = "/Game/EGE/Audio"


def log(message):
    unreal.log("[EGE build_audio] " + message)


def build():
    """build_content.py tarafindan cagrilir. Hata durumunda istisna firlatir."""
    missing = [name for name, _generator, _looping in ege_synth.SOUNDS
               if not unreal.EditorAssetLibrary.does_asset_exist(DESTINATION + "/" + name)]
    if not missing:
        log("butun sesler var, dokunulmadi (%d ses)" % len(ege_synth.SOUNDS))
        return

    project_dir = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
    source_dir = os.path.join(project_dir, "Saved", "EGE", "AudioSource")
    results = ege_synth.synthesize_all(source_dir)
    log("%d ses sentezlendi: %s" % (len(results), source_dir))

    tasks = []
    for name, path, _looping in results:
        if name not in missing:
            continue
        task = unreal.AssetImportTask()
        task.set_editor_property("filename", path)
        task.set_editor_property("destination_path", DESTINATION)
        task.set_editor_property("destination_name", name)
        task.set_editor_property("automated", True)
        task.set_editor_property("replace_existing", False)
        task.set_editor_property("save", True)
        tasks.append(task)

    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)

    for name, _path, looping in results:
        asset_path = DESTINATION + "/" + name
        if not unreal.EditorAssetLibrary.does_asset_exist(asset_path):
            raise RuntimeError("ses ice aktarilamadi: " + asset_path)
        if looping and name in missing:
            sound = unreal.load_asset(asset_path)
            sound.set_editor_property("looping", True)
            unreal.EditorAssetLibrary.save_loaded_asset(sound)

    log("%d ses ice aktarildi: %s" % (len(tasks), DESTINATION))
