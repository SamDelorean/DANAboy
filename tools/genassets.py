#!/usr/bin/env python3
"""Genera src/assets.h: la pantalla aprobada (docs/mockup.py) en 2 bpp,
en reposo y con todos los controles pulsados, mas las zonas de cada control.

Uso: python3 tools/genassets.py [--logo PNG] > src/assets.h
Requiere Pillow y fuentes DejaVu. --logo pega un PNG de 4 grises en el
hueco del rotulo (por defecto, el texto provisional de la maqueta).
"""
import argparse
from PIL import Image, ImageDraw, ImageFont

W, H = 560, 160
BK, DG, LG, WH = 0, 85, 170, 255
LEVEL = {WH: 0, LG: 1, DG: 2, BK: 3}      # valor de pixel en el LCD
F = "/usr/share/fonts/truetype/dejavu/"

# Zonas (x, y, ancho, alto) que cambian entre reposo y pulsado.
CX, CY, A_, R_ = 100, 102, 15, 48          # cruz: centro, medio brazo, radio
REGIONS = [
    ("RIGHT",  (CX + A_ + 1, CY - A_, R_ - A_, 2 * A_ + 1)),
    ("LEFT",   (CX - R_, CY - A_, R_ - A_, 2 * A_ + 1)),
    ("UP",     (CX - A_, CY - R_, 2 * A_ + 1, R_ - A_)),
    ("DOWN",   (CX - A_, CY + A_ + 1, 2 * A_ + 1, R_ - A_)),
    ("A",      (494 - 26, 108 - 26, 52, 52)),
    ("B",      (428 - 26, 124 - 26, 52, 52)),
    ("SELECT", (202, 126, 36, 24)),
    ("START",  (240, 126, 40, 24)),
]
# Indicadores del centro (dentro de la imagen Game Boy de 160x144 en (200,8)).
IND = {"SELECT": "SEL", "START": "START"}
IND_AB = [("B", (282, 126, 36, 24)), ("A", (320, 126, 37, 24))]
PLAY = (204, 26, 152, 96)                  # campo de prueba: x y w h (x/4 exacto)


def font(n, s):
    return ImageFont.truetype(F + n, s)


def render(pressed, logo):
    im = Image.new("L", (W, H), WH)
    d = ImageDraw.Draw(im)
    d.fontmode = "1"

    def center(cx, cy, s, f, fill=BK):
        l, t, r, b = d.textbbox((0, 0), s, font=f)
        d.text((cx - (l + r) // 2, cy - (t + b) // 2), s, font=f, fill=fill)

    # Izquierda: rotulo (provisional) y cruz
    if logo:
        lg = Image.open(logo).convert("L")
        im.paste(lg, ((200 - lg.width) // 2, max(0, (50 - lg.height) // 2)))
    else:
        center(100, 21, "Danaboy", font("DejaVuSerif-BoldItalic.ttf", 28))
        d.line((34, 40, 166, 40), fill=DG, width=2)
    a, r = A_, R_
    cross = [(CX-a,CY-r),(CX+a,CY-r),(CX+a,CY-a),(CX+r,CY-a),(CX+r,CY+a),(CX+a,CY+a),
             (CX+a,CY+r),(CX-a,CY+r),(CX-a,CY+a),(CX-r,CY+a),(CX-r,CY-a),(CX-a,CY-a)]
    d.polygon(cross, fill=BK if pressed else DG, outline=BK)
    for p in ([(100,59),(93,69),(107,69)], [(100,145),(93,135),(107,135)],
              [(57,102),(67,95),(67,109)], [(143,102),(133,95),(133,109)]):
        d.polygon(p, fill=WH)
    d.rectangle((CX-a+1, CY-a+1, CX+a-1, CY+a-1), fill=DG)  # centro siempre en reposo
    d.ellipse((93, 95, 107, 109), outline=LG, width=2)

    # Centro: marco 160x144 con carta de prueba
    d.rectangle((197, 5, 362, 154), outline=BK, width=2)
    for i, g in enumerate((WH, LG, DG, BK)):           # los 4 grises
        d.rectangle((202 + i * 39, 10, 202 + i * 39 + 37, 21), fill=g, outline=BK)
    x, y, w, h = PLAY
    d.rectangle((x - 1, y - 1, x + w, y + h), outline=BK)
    d.rectangle((x, y, x + w - 1, y + h - 1), fill=LG)
    small = font("DejaVuSans-Bold.ttf", 10)
    for name, (x, y, w, h) in [(n, rc) for n, rc in REGIONS if n in IND] + IND_AB:
        label = IND.get(name, name)
        d.rectangle((x, y, x + w - 1, y + h - 1), fill=BK if pressed else WH, outline=BK)
        center(x + w // 2, y + h // 2, label, small, WH if pressed else BK)

    # Derecha: artwork (marcador) y botones
    d.rectangle((394, 3, 525, 78), outline=BK, width=2)
    d.rectangle((398, 7, 521, 74), outline=LG)
    center(460, 40, "ARTWORK ROM", font("DejaVuSans-Bold.ttf", 11), DG)
    for label, x, y in (("B", 428, 124), ("A", 494, 108)):
        d.ellipse((x-26, y-26, x+25, y+25), fill=BK if pressed else DG, outline=BK, width=2)
        center(x, y, label, font("DejaVuSans-Bold.ttf", 24), WH)
    return im.point(lambda v: min((BK, DG, LG, WH), key=lambda g: abs(g - v)))


def pack(im):
    px = im.load()
    out = bytearray()
    for y in range(H):
        for x in range(0, W, 4):
            b = 0
            for i in range(4):
                b = (b << 2) | LEVEL[px[x + i, y]]
            out.append(b)
    return out


def carray(name, data):
    rows = [", ".join("0x%02x" % v for v in data[i:i + 20]) for i in range(0, len(data), 20)]
    return "static const uint8_t %s[%d] = {\n  %s\n};\n" % (name, len(data), ",\n  ".join(rows))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--logo")
    ap.add_argument("--png", help="guardar tambien las dos imagenes (prefijo)")
    o = ap.parse_args()
    normal, pressed = render(False, o.logo), render(True, o.logo)
    if o.png:
        normal.save(o.png + "_reposo.png"); pressed.save(o.png + "_pulsado.png")
    print("/* Generado por tools/genassets.py: no editar a mano. */")
    print("#include <stdint.h>")
    allreg = REGIONS + IND_AB
    print("enum { %s, REG_COUNT };" % ", ".join("REG_" + n for n, _ in REGIONS))
    print("typedef struct { int16_t x, y, w, h; } rect;")
    print("static const rect regions[REG_COUNT] = {\n%s\n};" % ",\n".join(
        "  {%d, %d, %d, %d}" % rc for _, rc in REGIONS))
    # Los indicadores A/B del centro se encienden con REG_A / REG_B.
    print("static const rect indicators_ab[2] = {%s};" % ", ".join(
        "{%d, %d, %d, %d}" % rc for _, rc in IND_AB))
    print("#define PLAY_X %d\n#define PLAY_Y %d\n#define PLAY_W %d\n#define PLAY_H %d" % PLAY)
    print("#define DPAD_CX %d\n#define DPAD_CY %d\n#define DPAD_R %d" % (CX, CY, R_))
    print("#define BTN_A_CX 494\n#define BTN_A_CY 108\n#define BTN_B_CX 428\n#define BTN_B_CY 124\n#define BTN_R 26")
    print(carray("bg_normal", pack(normal)))
    print(carray("bg_pressed", pack(pressed)))


if __name__ == "__main__":
    main()
