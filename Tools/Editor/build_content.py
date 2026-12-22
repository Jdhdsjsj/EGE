# -*- coding: utf-8 -*-
"""
EGE Bodycam - kodla uretilen tum asset'leri tek editor oturumunda uretir.

Calistirma (Tools/Bootstrap.ps1 bunu kendisi yapar):
    UnrealEditor-Cmd.exe <proje>.uproject -ExecutePythonScript="<repo>/Tools/Editor/build_content.py" -unattended -nosplash -nullrhi

Her adim kendi modulundedir ve yalnizca eksik olani uretir (harita ureticileri eksik aktorleri
ekler); bu yuzden betik tekrar tekrar calistirilabilir. Bootstrap, bu klasordeki betikler
degistiginde ya da beklenen bir asset eksik oldugunda betigi yeniden calistirir.
Yeni bir uretici eklemek icin: modulu bu klasore koy, build() islevi yaz, asagidaki STEPS
listesine ekle ve Tools/Bootstrap.ps1 icindeki beklenen asset listesini guncelle.

Sonuc, log'a "[EGE build_content] SONUC: ..." satiri olarak yazilir; Bootstrap bunu okur.
"""

import os
import sys
import traceback

import unreal

# Ayni klasordeki moduller ice aktarilabilsin.
EDITOR_SCRIPT_DIR = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "Tools", "Editor")
if EDITOR_SCRIPT_DIR not in sys.path:
    sys.path.insert(0, EDITOR_SCRIPT_DIR)

import build_audio            # noqa: E402  pylint: disable=wrong-import-position
import build_depot_map        # noqa: E402  pylint: disable=wrong-import-position
import build_dev_map          # noqa: E402  pylint: disable=wrong-import-position
import build_lens_material    # noqa: E402  pylint: disable=wrong-import-position
import build_materials        # noqa: E402  pylint: disable=wrong-import-position

# (ad, modul). Sira onemlidir: sonraki adimlar oncekilerin urettigi asset'leri kullanabilir.
STEPS = [
    ("lens materyali", build_lens_material),
    ("basit materyaller", build_materials),
    ("yer tutucu sesler", build_audio),
    ("gelistirme haritasi", build_dev_map),
    ("gorev haritasi", build_depot_map),
]


def main():
    failed = []
    for name, module in STEPS:
        try:
            module.build()
            unreal.log("[EGE build_content] tamam: " + name)
        except Exception:  # pylint: disable=broad-except
            failed.append(name)
            unreal.log_error("[EGE build_content] BASARISIZ: %s\n%s" % (name, traceback.format_exc()))

    if failed:
        unreal.log_error("[EGE build_content] SONUC: %d adim basarisiz (%s)" % (len(failed), ", ".join(failed)))
    else:
        unreal.log("[EGE build_content] SONUC: tum adimlar tamam")

    # Editor gozetimsiz calisirken betik bittiginde kapanmali.
    unreal.SystemLibrary.quit_editor()


main()
