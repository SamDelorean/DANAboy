#!/usr/bin/env python3
"""Danaboy screen mockup: native 560x160, 4 gray levels."""
from PIL import Image, ImageDraw, ImageFont
W, H = 560, 160
BK, DG, LG, WH = 0, 85, 170, 255
im = Image.new("L", (W, H), WH); d = ImageDraw.Draw(im); d.fontmode = "1"
F = "/usr/share/fonts/truetype/dejavu/"
def font(n, s): return ImageFont.truetype(F + n, s)
def center(cx, cy, s, f, fill=BK):
    l, t, r, b = d.textbbox((0, 0), s, font=f)
    d.text((cx - (l + r) // 2, cy - (t + b) // 2), s, font=f, fill=fill)
# Left panel: original wordmark
center(100, 21, "Danaboy", font("DejaVuSerif-BoldItalic.ttf", 28))
d.line((34, 40, 166, 40), fill=DG, width=2)
# D-pad: 30 px arms, 96 px square, centre (100,102)
cx, cy, a, r = 100, 102, 15, 48
cross = [(cx-a,cy-r),(cx+a,cy-r),(cx+a,cy-a),(cx+r,cy-a),(cx+r,cy+a),(cx+a,cy+a),
         (cx+a,cy+r),(cx-a,cy+r),(cx-a,cy+a),(cx-r,cy+a),(cx-r,cy-a),(cx-a,cy-a)]
d.polygon(cross, fill=DG, outline=BK)
for p in ([(100,59),(93,69),(107,69)], [(100,145),(93,135),(107,135)],
          [(57,102),(67,95),(67,109)], [(143,102),(133,95),(133,109)]):
    d.polygon(p, fill=WH)
d.ellipse((93, 95, 107, 109), outline=LG, width=2)
# Centre: Game Boy picture 1:1 at (200,8), original placeholder scene
d.rectangle((197, 5, 362, 154), outline=BK, width=2)
d.rectangle((200, 8, 359, 151), fill=LG)
d.polygon([(200,120),(235,78),(262,108),(300,62),(359,118),(359,151),(200,151)], fill=DG)
d.rectangle((200, 128, 359, 151), fill=BK)
d.ellipse((322, 20, 342, 40), fill=WH)
center(280, 40, "160 x 144", font("DejaVuSansMono-Bold.ttf", 14))
# Right panel: artwork box 128x72 at (396,5)
d.rectangle((394, 3, 525, 78), outline=BK, width=2)
d.rectangle((398, 7, 521, 74), outline=LG)
center(460, 40, "ARTWORK ROM", font("DejaVuSans-Bold.ttf", 11), DG)
# Buttons: diameter 52, B lower left, A upper right
for label, x, y in (("B", 428, 124), ("A", 494, 108)):
    d.ellipse((x-26, y-26, x+25, y+25), fill=DG, outline=BK, width=2)
    center(x, y, label, font("DejaVuSans-Bold.ttf", 24), WH)
im = im.point(lambda v: min((BK, DG, LG, WH), key=lambda g: abs(g - v)))
im.save("danaboy_560x160.png")
im.resize((W*3, H*3), Image.NEAREST).save("danaboy_vista_3x.png")
print(sorted(c for _, c in im.getcolors()), im.size)
