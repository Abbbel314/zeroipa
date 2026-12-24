#!/usr/bin/env python3
"""生成 ZeroIPA 应用图标，规矩与 ZeroFilmz / ZeroLoc 完全一致：

  256×256 RGBA，背景全透明、不画底板，只放一个大号单色图形（#8AC7FF 浅蓝）
  加白色镂空细节，启动器缩到 50px 左右仍清晰。
  图形 = Phosphor-Fill device-mobile（手机）+ 白色下载箭头（USB 侧载 IPA）。

同时产出 assets/images/zeroipa.png / _100 / _80，供模拟器与
/usr/share/APPLaunch/share/images/zeroipa.png（desktop Icon=）使用。
"""
import os

from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
INK = (0x8A, 0xC7, 0xFF)
WHITE = (255, 255, 255, 255)
GLYPH = "\ue1e0"          # Phosphor-Fill device-mobile
FONT = os.path.join(HERE, "assets", "fonts", "Phosphor-Fill.ttf")


def _glyph_mask(px):
    font = ImageFont.truetype(FONT, int(px))
    big = Image.new("L", (int(px * 2), int(px * 2)), 0)
    ImageDraw.Draw(big).text((int(px * 0.5), int(px * 0.5)), GLYPH,
                             font=font, fill=255, anchor="lt")
    return big.crop(big.getbbox())


def app_icon(size=256):
    """整块透明 + 大号手机（Phosphor-Fill device-mobile）+ 白色下载箭头。"""
    ss = 4
    S = size * ss
    s = S / 256.0
    im = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    mask = _glyph_mask(256)
    w, h = mask.size
    r = (212 * s) / float(h)
    mask = mask.resize((max(1, int(w * r)), max(1, int(h * r))), Image.LANCZOS)
    px = int(128 * s - mask.width / 2)
    py = int(128 * s - mask.height / 2)
    im.paste(INK + (255,), (px, py), mask)

    # 屏幕中央的白色下载箭头（圆头粗线，Phosphor 风格）
    d = ImageDraw.Draw(im)
    cx, cy = S // 2, S // 2
    lw = int(16 * s)
    d.line([(cx, cy - int(62 * s)), (cx, cy + int(30 * s))], fill=WHITE, width=lw)
    d.line([(cx - int(42 * s), cy - int(2 * s)),
            (cx, cy + int(40 * s)),
            (cx + int(42 * s), cy - int(2 * s))],
           fill=WHITE, width=lw, joint="curve")
    for x, y in ((cx, cy - int(62 * s)),
                 (cx - int(42 * s), cy - int(2 * s)),
                 (cx, cy + int(40 * s)),
                 (cx + int(42 * s), cy - int(2 * s))):
        d.ellipse([x - lw / 2, y - lw / 2, x + lw / 2, y + lw / 2], fill=WHITE)
    return im.resize((size, size), Image.LANCZOS)


def main():
    os.makedirs(os.path.join(HERE, "assets"), exist_ok=True)
    os.makedirs(os.path.join(HERE, "packaging"), exist_ok=True)
    os.makedirs(os.path.join(HERE, "assets", "images"), exist_ok=True)
    for size, name in [(512, "icon-512.png"), (256, "icon.png"), (128, "icon-128.png")]:
        render = app_icon(size)
        render.save(os.path.join(HERE, "assets", name))
        if name == "icon.png":
            render.save(os.path.join(HERE, "packaging", "icon.png"))
    for size, name in [(256, "zeroipa.png"),
                       (100, "zeroipa_100.png"),
                       (80, "zeroipa_80.png")]:
        app_icon(size).save(os.path.join(HERE, "assets", "images", name))
    print("图标已生成：assets/icon{,-128,-512}.png、packaging/icon.png、assets/images/zeroipa*.png")


if __name__ == "__main__":
    main()
