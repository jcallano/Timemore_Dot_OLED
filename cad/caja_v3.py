# -*- coding: utf-8 -*-
"""
Caja v3 del display OLED para la Timemore Black Mirror Dot.

Misma cuña que la v2 (encoder a la izquierda y OLED 2.42" a la derecha en el panel inclinado 25°), más
grande y con todas las aristas exteriores redondeadas. Por dentro:
  - módulo UPS JL-1P con su 18650 (sustituye al portapilas y al TP4056); su USB-C de carga sale por detrás;
  - WeAct ESP32-S3-A elevado, con los dupont hacia abajo y los USB-C por el lateral derecho;
  - MAX31865 para la PT100, con la sonda por un GX16 de 3 pines en la trasera;
  - placa perforada de 30 x 30 mm que reparte 3,3 V y GND;
  - interruptor MTS-103 en la trasera.

Piezas: Carcasa (paredes y panel), Base (suelo con los soportes de las placas) y dos pisadores de la OLED.
La base se atornilla desde abajo a insertos M3 de la carcasa.

    "C:\\Program Files\\FreeCAD 1.1\\bin\\freecadcmd.exe" caja_v3.py   -> STL, STEP y comprobación de choques
    "C:\\Program Files\\FreeCAD 1.1\\bin\\freecad.exe" caja_v3.py      -> además, el ensamble con colores

Ejes: X a lo ancho (centro en 0, +X a la derecha mirando la pantalla), Y hacia atrás (0 = frente),
Z hacia arriba (0 = apoyo). Panel: u = X, s a lo largo de la pendiente desde la arista delantera de arriba,
w hacia fuera del panel (la cara exterior es w = 0).
"""
import math
import os

import FreeCAD as App
import Part
import Mesh

# ---------------------------------------------------------------- caja
W = 160.0            # ancho exterior (v2: 124)
D = 108.0            # fondo exterior (v2: 78)
HF = 36.0            # alto delante (v2: 28)
ANG = 25.0           # inclinación del panel
T = 2.4              # paredes, panel y suelo (el EC11 admite panel de hasta 2,5)
R = 5.0              # redondeo de las aristas exteriores
HB = 8.0             # altura de la base (por encima, la carcasa)
LIP_H, LIP_T, FITL = 4.0, 1.6, 0.25   # labio de centrado de la base y su holgura
CLR = 0.25           # holgura de impresión por lado

# cierre: torretas de la carcasa con inserto M3 x 5 x Ø4,2; tornillos M3 x 10 desde abajo
POST_D = 8.0
INS_M3_D, INS_M3_L = 4.0, 7.0
SCREW_D, HEAD_D, HEAD_H = 3.4, 6.5, 2.0
FOOT_D, FOOT_DEPTH = 10.0, 1.0       # patas de goma adhesivas

# ---------------------------------------------------------------- panel: OLED y encoder
OLED_X, OLED_S = 25.0, 40.0          # centro del PCB de la OLED
OLED_W, OLED_H, OLED_PCB_T = 70.0, 48.0, 0.96
MOD_W, MOD_H, MOD_T = 63.0, 40.0, 3.1   # cristal con su marco metálico (medido)
GLASS_OFF = -0.42                    # centro del cristal respecto al del PCB, a lo largo de s
OLED_REC = 0.3                       # el cristal queda 0,3 mm hundido
OLED_D0 = OLED_REC + MOD_T           # profundidad de la cara delantera del PCB
STOP_W = 2.4
HDR_FRONT = 2.1                      # pines del header que asoman por delante del PCB
INS_M25_D, INS_M25_L = 3.4, 3.5      # inserto M2.5 x 3 x Ø3,5
SCR_M25_D = 2.8
BOSS_D = 7.0
BOSS_U = OLED_W / 2 + 0.4 + BOSS_D / 2
BOSS_S = 15.0
PIS_T, PIS_RIB, PIS_IN, PIS_PRE = 2.5, 1.0, 2.6, 0.15
BOSS_TOP = OLED_D0 + OLED_PCB_T + PIS_RIB - PIS_PRE   # profundidad de la cara de apoyo de las torretas

ENC_X, ENC_S = -50.0, 40.0
ENC_HOLE = 7.4
ENC_BODY_H = 6.5

# ---------------------------------------------------------------- base: placas
# UPS JL-1P (STL de ref_newbatholderwithups): PCB 89,4 x 22, agujeros Ø3,2 en (±42, ±8,2), USB-C en el extremo
# -X del módulo, portapilas debajo (21,5 mm). Va a lo largo de Y con el USB-C en la pared trasera.
UPS_X = -25.0
UPS_LIFT = 23.0
UPS_POST_D = 6.0                     # hacia el portapilas
UPS_POST_BIG, UPS_POST_OFF = 8.0, 1.0   # el resto de la torreta: Ø8 desplazado 1 mm hacia fuera
UPS_HOLES = [(-42.0, -8.2), (-42.0, 8.2), (42.0, -8.2), (42.0, 8.2)]
UPS_PORT_TIP = -46.0
UPS_PORT_ZC = 3.25
USB_CUT = (13.5, 8.5, 2.5)           # hueco para la clavija USB-C (ancho, alto, radio): cabe una funda gruesa

# WeAct ESP32-S3-A (STEP oficial): 62,7 x 31,2, sin agujeros. Dupont hacia abajo; USB-C por el lateral derecho.
ESP_L, ESP_W = 62.7, 31.2
ESP_LIFT = 22.0
ESP_GAP = 1.0                        # hueco placa-pared del lado del USB
ESP_CY = 85.0
ESP_USB_SEP, ESP_USB_Z = 11.2, 2.7
ESP_FORK = 2.5
HOOK_T, HOOK_LW, HOOK_LH = 1.6, 0.8, 1.2

# MAX31865 (como el de Adafruit): 25,4 x 27,94, dos agujeros Ø2,5 del lado de las borneras
MOD_LIFT = 10.0
MOD_POST_D, MOD_PILOT_D, MOD_PILOT_L = 8.0, 2.1, 6.0
MOD_TIP_D, MOD_TIP_L = 5.5, 3.5
MAX_SIZE = (25.4, 27.94)
MAX_HOLES = [(2.54, 25.4), (22.86, 25.4)]
MAX_LEDGE = (-2.0, 1.2)
MAX_AT = (20.0, 30.0)                # esquina del lado de los pines; borneras hacia atrás (+Y)

# placa perforada de 30 x 30 mm con los rieles de 3,3 V y GND (agujeros de esquina: MEDIR)
RAILS = (-57.0, 77.0, 30.0, 30.0)    # centro x, centro y, lado X, lado Y
RAILS_LIFT = 8.0
RAILS_HOLE_IN = 2.5
RAILS_POST_D, RAILS_PILOT_D, RAILS_PILOT_L = 7.0, 1.8, 6.0
RAILS_TIP_D, RAILS_TIP_L = 4.5, 2.5

# ---------------------------------------------------------------- trasera
GX16_D = 16.2
GX16 = (40.0, 52.0)                  # x, z (vista desde delante)
SW_D = 6.4                           # MTS-103, rosca M6
SWITCH = (-60.0, 42.0)

HERE = os.path.dirname(os.path.abspath(__file__)) if "__file__" in globals() else os.getcwd()
SN, CS = math.sin(math.radians(ANG)), math.cos(math.radians(ANG))
HBK = HF + D * math.tan(math.radians(ANG))        # alto detrás


# ---------------------------------------------------------------- utilidades
def box(x0, y0, z0, dx, dy, dz):
    return Part.makeBox(dx, dy, dz, App.Vector(x0, y0, z0))


def cyl(r, h, p, d=App.Vector(0, 0, 1)):
    return Part.makeCylinder(r, h, p, d)


def tower(p, d, h, body_d, tip_d=None, tip_l=0.0, flare=2.5):
    """Torre con cono de refuerzo en la raíz y, si se pide, una punta más fina en los últimos tip_l mm."""
    d = App.Vector(d)
    body_l = h - (tip_l if tip_d else 0.0)
    t = cyl(body_d / 2.0, body_l + 0.5, p - d * 0.5, d)
    if flare > 0:
        t = t.fuse(Part.makeCone(body_d / 2.0 + flare, body_d / 2.0, flare, p - d * 0.01, d))
    if tip_d:
        t = t.fuse(cyl(tip_d / 2.0, tip_l + 0.01, p + d * (body_l - 0.01), d))
    return t


def rrect(w, h, r):
    r = min(r, w / 2.0 - 0.01, h / 2.0 - 0.01)
    f = Part.Face(Part.makePolygon([App.Vector(-w / 2, -h / 2, 0), App.Vector(w / 2, -h / 2, 0),
                                    App.Vector(w / 2, h / 2, 0), App.Vector(-w / 2, h / 2, 0),
                                    App.Vector(-w / 2, -h / 2, 0)]))
    return f.makeOffset2D(-r).makeOffset2D(r) if r > 0 else f


def panel_matrix():
    """Local del panel (u, s, w) -> mundo."""
    return App.Matrix(1, 0, 0, 0,
                      0, CS, -SN, 0,
                      0, SN, CS, HF,
                      0, 0, 0, 1)


def on_panel(shape):
    s = shape.copy()
    s.transformShape(panel_matrix())
    return s


def pbox(u0, s0, w0, du, ds, dw):
    return on_panel(box(u0, s0, w0, du, ds, dw))


def pcyl(r, u, s, w0, h):
    """Cilindro perpendicular al panel, de w0 a w0 + h."""
    return on_panel(cyl(r, h, App.Vector(u, s, w0)))


def wedge(o):
    prof = Part.Face(Part.makePolygon([App.Vector(0, 0, 0), App.Vector(0, 0, HF), App.Vector(0, D, HBK),
                                       App.Vector(0, D, 0), App.Vector(0, 0, 0)]))
    if o > 0:
        prof = prof.makeOffset2D(-o, join=2)
    prof.translate(App.Vector(-W / 2.0 + o, 0, 0))
    solid = prof.extrude(App.Vector(W - 2 * o, 0, 0))
    return solid.makeFillet(max(R - o, 0.6), solid.Edges)


def back_cut(x, z, face2d, depth=T + 2.0):
    f = face2d.copy()
    f.rotate(App.Vector(0, 0, 0), App.Vector(1, 0, 0), 90)
    f.translate(App.Vector(x, D - T - 1.0, z))
    return f.extrude(App.Vector(0, depth, 0))


def hook(x0, x1, y_face, z_lip, toward):
    """Gancho de clip: columna desde el suelo y una con chaflán que vuela hacia la placa (toward = +1/-1 en Y)."""
    col_y = y_face if toward < 0 else y_face - HOOK_T
    col = box(x0, col_y, T - 0.5, x1 - x0, HOOK_T, z_lip + HOOK_LH - T + 0.5)
    tri = Part.Face(Part.makePolygon([App.Vector(0, 0, 0), App.Vector(0, toward * HOOK_LW, 0),
                                      App.Vector(0, 0, HOOK_LH), App.Vector(0, 0, 0)]))
    lip = tri.extrude(App.Vector(x1 - x0, 0, 0))
    lip.translate(App.Vector(x0, y_face, z_lip))
    return col.fuse(lip)


# ---------------------------------------------------------------- posiciones
def post_spots():
    xi = W / 2.0 - T - 3.0
    yf, yb = T + 3.0, D - T - 3.0
    return [(-xi, yf), (xi, yf), (-xi, 50.0), (xi, 60.0), (-xi, yb), (0.0, yb)]


def ups_center_y():
    return (D - T - 0.3) + UPS_PORT_TIP


def ups_port_z():
    return T + UPS_LIFT + UPS_PORT_ZC


def esp_box():
    """Hueco de la placa del ESP32 con holgura: x0, x1, y0, y1, z de su cara inferior."""
    x1 = W / 2.0 - T - ESP_GAP + CLR
    x0 = x1 - ESP_L - 2 * CLR
    return x0, x1, ESP_CY - ESP_W / 2 - CLR, ESP_CY + ESP_W / 2 + CLR, T + ESP_LIFT


def max_posts():
    return [(MAX_AT[0] + hx, MAX_AT[1] + hy) for (hx, hy) in MAX_HOLES]


def rails_holes():
    cx, cy, lx, ly = RAILS
    dx, dy = lx / 2.0 - RAILS_HOLE_IN, ly / 2.0 - RAILS_HOLE_IN
    return [(cx + sx * dx, cy + sy * dy) for sx in (-1, 1) for sy in (-1, 1)]


# ---------------------------------------------------------------- carcasa
def make_carcasa():
    outer, inner = wedge(0.0), wedge(T)
    body = outer.cut(inner).common(box(-W, -10, HB, 2 * W, D + 20, HBK + 10))

    # torretas del cierre, pegadas a las paredes. Suben hasta el panel: impresa con el panel en la cama,
    # una torreta corta acabaría colgando hacia abajo y necesitaría soporte; así se sostiene sola.
    for (px, py) in post_spots():
        body = body.fuse(cyl(POST_D / 2.0, HBK, App.Vector(px, py, HB)).common(outer))

    # OLED: topes a los lados de la ventana y torretas de los pisadores
    win_w, win_h = MOD_W + 2 * CLR, MOD_H + 2 * CLR
    stop_u = win_w / 2 + 0.3
    for sg in (-1, 1):
        u0 = OLED_X + stop_u if sg > 0 else OLED_X - stop_u - STOP_W
        body = body.fuse(pbox(u0, OLED_S - OLED_H / 2 + 2, -OLED_D0, STOP_W, OLED_H - 4, OLED_D0 - T + 0.3))
    for su in (-1, 1):
        for ss in (-1, 1):
            body = body.fuse(pcyl(BOSS_D / 2.0, OLED_X + su * BOSS_U, OLED_S + ss * BOSS_S,
                                  -BOSS_TOP, BOSS_TOP - T + 0.5))

    cuts = []
    for (px, py) in post_spots():
        cuts.append(cyl(INS_M3_D / 2.0, INS_M3_L + 1, App.Vector(px, py, HB - 1)))
    for su in (-1, 1):
        for ss in (-1, 1):
            cuts.append(pcyl(INS_M25_D / 2.0, OLED_X + su * BOSS_U, OLED_S + ss * BOSS_S,
                             -BOSS_TOP - 0.1, INS_M25_L + 0.1))
    ws0 = OLED_S + GLASS_OFF - win_h / 2
    cuts.append(pbox(OLED_X - win_w / 2, ws0, -T - 1, win_w, win_h, T + 2))
    hdr_w = OLED_D0 - HDR_FRONT - 0.4                     # pared que queda sobre los pines del header
    cuts.append(pbox(OLED_X - 6.5, OLED_S + 20.4, -T - 1, 13.0, 4.6, T + 1 - hdr_w))
    cuts.append(pcyl(ENC_HOLE / 2.0, ENC_X, ENC_S, -T - 1, T + 2))
    # trasera: USB-C del UPS, interruptor y GX16
    cuts.append(back_cut(UPS_X, ups_port_z(), rrect(*USB_CUT)))
    cuts.append(back_cut(SWITCH[0], SWITCH[1], Part.Face(Part.Wire(Part.makeCircle(SW_D / 2.0)))))
    cuts.append(back_cut(GX16[0], GX16[1], Part.Face(Part.Wire(Part.makeCircle(GX16_D / 2.0)))))
    # lateral derecho: los dos USB-C del ESP32
    x0, x1, y0, y1, ez = esp_box()
    slot = USB_CUT[0] + ESP_USB_SEP
    cuts.append(box(W / 2.0 - T - 1, ESP_CY - slot / 2, ez + ESP_USB_Z - USB_CUT[1] / 2, T + 2, slot, USB_CUT[1]))
    for c in cuts:
        body = body.cut(c)
    return body.removeSplitter()


# ---------------------------------------------------------------- pisadores
def make_pisadores():
    pis_len = 2 * BOSS_S + BOSS_D + 2
    pis_w = BOSS_U - OLED_W / 2 + PIS_IN + BOSS_D / 2
    out = []
    for name, sg in (("PisadorOLED_izq", -1), ("PisadorOLED_der", 1)):
        if sg > 0:
            u0 = OLED_X + OLED_W / 2 - PIS_IN
            r0 = u0
        else:
            u0 = OLED_X - OLED_W / 2 + PIS_IN - pis_w
            r0 = OLED_X - OLED_W / 2 + 0.2
        plate = pbox(u0, OLED_S - pis_len / 2, -BOSS_TOP - PIS_T, pis_w, pis_len, PIS_T)
        rib = pbox(r0, OLED_S - OLED_H / 2 + 4, -BOSS_TOP, PIS_IN - 0.2, OLED_H - 8, PIS_RIB)
        p = plate.fuse(rib)
        for ss in (-1, 1):
            p = p.cut(pcyl(SCR_M25_D / 2.0, OLED_X + sg * BOSS_U, OLED_S + ss * BOSS_S,
                           -BOSS_TOP - PIS_T - 1, PIS_T + 2))
        out.append((name, p.removeSplitter()))
    return out


# ---------------------------------------------------------------- base
def make_base():
    outer, inner = wedge(0.0), wedge(T)
    base = outer.common(box(-W, -10, -1, 2 * W, D + 20, HB + 1)).cut(
        inner.common(box(-W, -10, T, 2 * W, D + 20, HB + 1)))

    # labio de centrado por dentro de las paredes de la carcasa
    lip = wedge(T + FITL).cut(wedge(T + FITL + LIP_T)).common(box(-W, -10, HB - 0.5, 2 * W, D + 20, LIP_H + 0.5))
    # repisa bajo el labio que lo une a la pared de la base (por debajo de la junta)
    lip = lip.fuse(wedge(T - 0.2).cut(wedge(T + FITL + LIP_T)).common(box(-W, -10, HB - 3.0, 2 * W, D + 20, 3.0)))
    for (px, py) in post_spots():
        lip = lip.cut(cyl(POST_D / 2.0 + CLR + 0.3, LIP_H + 2, App.Vector(px, py, HB - 1)))
    base = base.fuse(lip)

    # columnas de los tornillos del cierre (hasta la junta), con paso y cajeado de la cabeza
    for (px, py) in post_spots():
        base = base.fuse(cyl(POST_D / 2.0, HB, App.Vector(px, py, 0)).common(outer))
        base = base.cut(cyl(SCREW_D / 2.0, HB + 2, App.Vector(px, py, -1)))
        base = base.cut(cyl(HEAD_D / 2.0, HEAD_H + 1, App.Vector(px, py, -1)))

    for fx in (-W / 2.0 + 18, W / 2.0 - 18):
        for fy in (18.0, D - 18.0):
            base = base.cut(cyl(FOOT_D / 2.0, FOOT_DEPTH + 1, App.Vector(fx, fy, -1)))

    # UPS: 4 torretas con inserto M2.5 y un nervio hacia fuera del portapilas. Son excéntricas: hacia el
    # portapilas (a 3,7 mm del eje) se quedan en Ø6, y hacia los lados y hacia fuera engordan, para que el
    # inserto no abra la pared al meterlo en caliente.
    yc = ups_center_y()
    for (hx, hy) in UPS_HOLES:
        px, py = UPS_X + hy, yc - hx
        away = -1.0 if hx > 0 else 1.0                  # sentido en Y que se aleja del portapilas
        base = base.fuse(cyl(UPS_POST_D / 2.0, UPS_LIFT + 0.5, App.Vector(px, py, T - 0.5)))
        base = base.fuse(cyl(UPS_POST_BIG / 2.0, UPS_LIFT + 0.5,
                             App.Vector(px, py + away * UPS_POST_OFF, T - 0.5)).common(inner))
        if hx > 0:
            base = base.fuse(box(px - 1.2, py - 6.0, T - 0.5, 2.4, 6.0, UPS_LIFT + 0.5))
        else:
            rl = min(6.0, D - T - FITL - LIP_T - 0.3 - py)
            base = base.fuse(box(px - 1.2, py, T - 0.5, 2.4, rl, UPS_LIFT + 0.5))
        base = base.cut(cyl(INS_M25_D / 2.0, INS_M25_L + 0.1, App.Vector(px, py, T + UPS_LIFT - INS_M25_L)))

    # ESP32: bastidor central entre las dos filas de dupont, horquilla del lado de la antena y dos ganchos
    x0, x1, y0, y1, ez = esp_box()
    fr = box(x0 + 7, ESP_CY - 9, T - 0.5, x1 - x0 - 14, 18, ez - T + 0.5)
    fr = fr.cut(box(x0 + 9, ESP_CY - 7, T, x1 - x0 - 18, 14, ez))
    base = base.fuse(fr)
    for (ya, yb) in ((y0 - 1.5, y0 + 2.6), (y1 - 2.6, y1 + 1.5)):
        blk = box(x0 - 3, ya, T - 0.5, 3 + ESP_FORK, yb - ya, ez - T + 1.6 + 0.3 + 1.5 + 0.5)
        blk = blk.cut(box(x0, ya - 1, ez, ESP_FORK + 1, yb - ya + 2, 1.6 + 0.3))
        base = base.fuse(blk)
    hz = ez + 1.6 + 0.15
    base = base.fuse(hook(x1 - 4.0, x1 - 1.2, y0, hz, +1))
    base = base.fuse(hook(x1 - 4.0, x1 - 1.2, y1, hz, -1))

    # MAX31865: dos torres a sus agujeros y un nervio con reborde bajo el borde de los pines
    for (px, py) in max_posts():
        base = base.fuse(tower(App.Vector(px, py, T), App.Vector(0, 0, 1), MOD_LIFT, MOD_POST_D, MOD_TIP_D, MOD_TIP_L))
    y0l, y1l = MAX_AT[1] + MAX_LEDGE[0], MAX_AT[1] + MAX_LEDGE[1]
    base = base.fuse(box(MAX_AT[0], y0l, T - 0.5, MAX_SIZE[0], y1l - y0l, MOD_LIFT + 0.5))
    base = base.fuse(box(MAX_AT[0], y0l, T + MOD_LIFT - 0.01, MAX_SIZE[0], -MAX_LEDGE[0] - 0.3, 1.6 + 1.0))
    for gx in (MAX_AT[0] + 4.0, MAX_AT[0] + MAX_SIZE[0] - 6.4):
        base = base.fuse(box(gx, y0l - 2.5, T - 0.5, 2.4, 2.5, 6.0))
    for (px, py) in max_posts():
        base = base.cut(cyl(MOD_PILOT_D / 2.0, MOD_PILOT_L + 0.1, App.Vector(px, py, T + MOD_LIFT - MOD_PILOT_L)))

    # placa de rieles: 4 postes con piloto para M2 rosca chapa
    for (px, py) in rails_holes():
        base = base.fuse(tower(App.Vector(px, py, T), App.Vector(0, 0, 1), RAILS_LIFT, RAILS_POST_D,
                               RAILS_TIP_D, RAILS_TIP_L))
        base = base.cut(cyl(RAILS_PILOT_D / 2.0, RAILS_PILOT_L + 0.1, App.Vector(px, py, T + RAILS_LIFT - RAILS_PILOT_L)))
    return base.removeSplitter()


# ---------------------------------------------------------------- componentes (comprobación y ensamble)
def load_step(path, matrix=None):
    if not os.path.exists(path):
        return None
    s = Part.read(path)
    if matrix is not None:
        s.transformShape(matrix)          # giros puros: transformGeometry los estropea
    return s


def components():
    """{nombre: (forma, color)} con todo lo que va dentro, en su sitio."""
    out = {}
    oled = load_step(os.path.join(HERE, "ref_oled", "OLED_2.42_IIC_v1.1.step"),
                     App.Matrix(-1, 0, 0, 0, 0, 0, 1, 0, 0, 1, 0, 0, 0, 0, 0, 1))
    if oled is not None:
        oled.translate(App.Vector(OLED_X, OLED_S, -OLED_D0))
        oled = on_panel(oled)
    else:
        oled = pbox(OLED_X - OLED_W / 2, OLED_S - OLED_H / 2, -OLED_D0 - OLED_PCB_T, OLED_W, OLED_H, MOD_T + OLED_PCB_T)
    out["OLED"] = (oled, (0.10, 0.25, 0.55))
    # dupont del header con los pines doblados hacia atrás, paralelos al panel
    out["OLED_dupont"] = (pbox(OLED_X - 6, OLED_S + 23.5, -OLED_D0 - 3.46 - 3.0, 12, 18, 3.0), (0.1, 0.1, 0.1))

    enc = load_step(os.path.join(HERE, "ref_encoder", "ec11_v2.step"),
                    App.Matrix(-1, 0, 0, 0, 0, -1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1))
    if enc is not None:
        enc.translate(App.Vector(ENC_X, ENC_S, -T - ENC_BODY_H))
        enc = on_panel(enc)
    else:
        enc = pbox(ENC_X - 6, ENC_S - 5.9, -T - ENC_BODY_H, 12, 11.8, ENC_BODY_H)
    out["Encoder"] = (enc, (0.15, 0.35, 0.75))
    out["Encoder_dupont"] = (pbox(ENC_X - 7, ENC_S + 4.1, -T - ENC_BODY_H - 4.1 - 20, 14, 8, 20), (0.1, 0.1, 0.1))
    out["Mando"] = (pcyl(12.0, ENC_X, ENC_S, 1.0, 16.0), (0.85, 0.45, 0.12))

    x0, x1, y0, y1, ez = esp_box()
    esp = load_step(os.path.join(HERE, "ref_weact", "WeAct_ESP32S3-A.step"))
    if esp is not None:
        esp = esp.transformed(App.Placement(App.Vector(W / 2.0 - T - ESP_GAP, ESP_CY + 15.24, ez),
                                            App.Rotation(App.Vector(0, 0, 1), 180)).toMatrix())
    else:
        esp = box(x0 + CLR, y0 + CLR, ez, ESP_L, ESP_W, 1.6).fuse(
            box(x0 + CLR - 6.2, ESP_CY - 9, ez + 1.6, 25.5, 18, 3.1))
    out["ESP32"] = (esp, (0.05, 0.45, 0.20))
    dup = [box(x1 - CLR - 59.2, ESP_CY + sg * 13.97 - 1.3, ez - 20, 55.9, 2.6, 20) for sg in (-1, 1)]
    out["ESP32_dupont"] = (Part.makeCompound(dup), (0.1, 0.1, 0.1))

    yc, zb = ups_center_y(), T + UPS_LIFT
    ups = box(UPS_X - 11.0, yc - 44.7, zb, 22.0, 89.4, 1.6).fuse([
        box(UPS_X - 4.43, yc + 39.0, zb + 1.6, 8.86, 7.0, 3.3),           # USB-C
        box(UPS_X - 10.4, yc - 39.0, zb - 21.5, 20.8, 78.0, 21.5),        # portapilas
        box(UPS_X - 3.4, yc - 29.3, zb + 1.6, 6.8, 50.5, 5.6)])           # componentes de arriba
    out["UPS"] = (ups, (0.15, 0.15, 0.15))

    mx, my = MAX_AT
    mz = T + MOD_LIFT
    maxs = box(mx, my, mz, MAX_SIZE[0], MAX_SIZE[1], 1.6).fuse([
        box(mx + 5.5, my + MAX_SIZE[1] - 7.2, mz + 1.6, 14.5, 7.0, 10.0),  # borneras
        box(mx + 3.0, my + 1.4, mz + 1.6, 19.5, 2.6, 2.5 + 14.0),          # tira de pines y dupont hacia arriba
        box(mx + 6.0, my + 6.0, mz + 1.6, 13.0, 12.0, 2.5)])               # componentes
    out["MAX31865"] = (maxs, (0.35, 0.15, 0.55))

    cx, cy, lx, ly = RAILS
    rz = T + RAILS_LIFT
    rails = box(cx - lx / 2, cy - ly / 2, rz, lx, ly, 1.6).fuse([
        box(cx - lx / 2 + 5.5, cy - ly / 2 + 5.5, rz - 2.5, lx - 11, ly - 11, 2.5),   # soldaduras (fuera de las esquinas)
        box(cx - lx / 2 + 4, cy - ly / 2 + 4, rz + 1.6, lx - 8, ly - 8, 11.0)])     # pines y dupont
    out["Placa_rieles"] = (rails, (0.20, 0.45, 0.70))

    gx, gz = GX16
    out["GX16"] = (cyl(8.0, 22.0, App.Vector(gx, D - T, gz), App.Vector(0, -1, 0)).fuse([
        cyl(10.0, 2.0, App.Vector(gx, D - T, gz), App.Vector(0, -1, 0)),
        cyl(9.5, 3.0, App.Vector(gx, D, gz), App.Vector(0, 1, 0))]), (0.75, 0.75, 0.78))
    sx, sz = SWITCH
    out["Interruptor"] = (box(sx - 4, D - T - 18, sz - 6.5, 8, 18, 13).fuse([
        cyl(3.0, 9.0, App.Vector(sx, D - T, sz), App.Vector(0, 1, 0))]), (0.75, 0.75, 0.78))
    return out


# ---------------------------------------------------------------- ejecución
def main():
    carcasa = make_carcasa()
    base = make_base()
    pis = make_pisadores()
    printed = [("Carcasa", carcasa, (0.92, 0.92, 0.90)), ("Base", base, (0.22, 0.22, 0.25))] + \
        [(n, s, (0.85, 0.45, 0.12)) for (n, s) in pis]
    for n, s, _c in printed:
        bb = s.BoundBox
        print("%s: valido=%s solidos=%d vol=%.0f cm3  %.0f x %.0f x %.0f" % (
            n, s.isValid(), len(s.Solids), s.Volume / 1000, bb.XLength, bb.YLength, bb.ZLength))
        Mesh.export([_feature(n, s)], os.path.join(HERE, n + ".stl"))
    Part.export([_feature(n, s) for n, s, _c in printed], os.path.join(HERE, "caja_display_timemore.step"))

    comps = components()
    print("Choques (mm3):")
    worst = 0.0
    names = [(n, s) for n, s, _c in printed] + [(n, v[0]) for n, v in comps.items()]
    for i in range(len(names)):
        for j in range(i + 1, len(names)):
            a, b = names[i], names[j]
            if a[0].split("_")[0] == b[0].split("_")[0]:
                continue
            if {a[0], b[0]} == {"Encoder", "Mando"}:
                continue                      # el eje entra en el mando
            if "OLED" in (a[0], b[0]) and (a[0] + b[0]).count("Pisador"):
                continue                      # el nervio del pisador aprieta el PCB 0,15 mm a propósito
            v = _common(a[1], b[1])
            if v > 0.5 or v < 0:
                print("  %s x %s: %.1f" % (a[0], b[0], v))
            worst = max(worst, v)
    print("  peor: %.1f mm3" % worst)
    print("Alto detras: %.1f mm" % HBK)

    try:
        import FreeCADGui as Gui
        gui = Gui.getMainWindow() is not None
    except Exception:
        gui = False
    doc = App.newDocument("caja_v3")
    for n, s, c in printed:
        _add(doc, n, s, c, gui)
    grp = doc.addObject("App::DocumentObjectGroup", "Componentes")
    ups_stl = os.path.join(HERE, "ref_newbatholderwithups", "JL-1P-with-18650-battery-holder.stl")
    for n, (s, c) in comps.items():
        if n == "UPS" and os.path.exists(ups_stl):
            m = doc.addObject("Mesh::Feature", "UPS_JL1P")
            m.Mesh = Mesh.Mesh(ups_stl)
            m.Placement = App.Placement(App.Vector(UPS_X, ups_center_y(), T + UPS_LIFT),
                                        App.Rotation(App.Vector(0, 0, 1), -90))
            if gui:
                m.ViewObject.ShapeColor = c
            grp.addObject(m)
            continue
        grp.addObject(_add(doc, n, s, c, gui))
    doc.recompute()
    doc.saveAs(os.path.join(HERE, "caja_v3_ensamble.FCStd"))
    if gui:
        Gui.SendMsgToActiveView("ViewFit")
        Gui.activeDocument().activeView().viewIsometric()
    print("GUARDADO")


def _common(a, b):
    """Volumen común, sólido a sólido; si un sólido del STEP no se deja (el EC11 trae uno defectuoso), su caja."""
    v = 0.0
    for sa in (a.Solids or [a]):
        for sb in (b.Solids or [b]):
            if not sa.BoundBox.intersect(sb.BoundBox):
                continue
            try:
                v += sa.common(sb).Volume
            except Exception:
                bb = sb.BoundBox
                v += sa.common(box(bb.XMin, bb.YMin, bb.ZMin, bb.XLength, bb.YLength, bb.ZLength)).Volume
    return v


_tmp = None


def _feature(n, s):
    global _tmp
    if _tmp is None:
        _tmp = App.newDocument("tmp_export")
    o = _tmp.addObject("Part::Feature", n)
    o.Shape = s
    return o


def _add(doc, n, s, c, gui):
    o = doc.addObject("Part::Feature", n)
    o.Shape = s
    if gui:
        o.ViewObject.ShapeColor = c
    return o


main()
