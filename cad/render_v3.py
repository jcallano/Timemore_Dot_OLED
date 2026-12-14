# -*- coding: utf-8 -*-
"""Renders de la caja v3 con el visor de FreeCAD (con interfaz):
    "C:\\Program Files\\FreeCAD 1.1\\bin\\freecad.exe" render_v3.py
Genera la caja con colores (caja_v3.py), guarda renders/v3_*.png, deja renders/LISTO.txt y se cierra."""
import os
import re
import traceback
import FreeCAD as App
import FreeCADGui as Gui

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "renders")
LOG = os.path.join(OUT, "LISTO.txt")


def main():
    App.ParamGet("User parameter:BaseApp/Preferences/View").SetInt("AntiAliasing", 4)
    exec(open(os.path.join(HERE, "caja_v3.py"), encoding="utf-8").read(),
         {"__file__": os.path.join(HERE, "caja_v3.py"), "__name__": "caja_v3"})
    doc = App.ActiveDocument
    view = Gui.ActiveDocument.ActiveView
    view.setCameraType("Perspective")
    Gui.updateGui()

    def camera(az, elev):
        r = App.Rotation(App.Vector(0, 0, 1), az).multiply(App.Rotation(App.Vector(1, 0, 0), 90 - elev))
        view.setCameraOrientation(r.Q)
        Gui.updateGui()

    def fit(margin=1.08):
        view.fitAll()
        Gui.updateGui()
        cam = view.getCamera()
        m = re.search(r"heightAngle\s+([0-9.eE+-]+)", cam)
        if m:
            view.setCamera(cam[:m.start(1)] + repr(float(m.group(1)) * margin) + cam[m.end(1):])
        Gui.updateGui()

    def shot(name):
        Gui.updateGui()
        view.saveImage(os.path.join(OUT, name), 1600, 1200, "White")

    carc = doc.getObject("Carcasa")
    camera(-28, 18); fit(); shot("v3_frente.png")
    camera(152, 20); fit(); shot("v3_trasera.png")
    carc.ViewObject.Transparency = 80
    camera(-35, 35); fit(); shot("v3_interior.png")
    camera(145, 35); fit(); shot("v3_interior_trasera.png")
    carc.ViewObject.Visibility = False
    view.setCameraType("Orthographic")
    camera(0, 90); fit(); shot("v3_planta.png")


try:
    main()
    open(LOG, "w").write("ok\n")
except Exception:
    open(LOG, "w").write(traceback.format_exc())
os._exit(0)
