"""Generate the HealthTracker SVG icon set and the Windows .ico app icon."""
import math
import pathlib

from PIL import Image, ImageDraw

BASE = pathlib.Path(__file__).parent
ICONS = BASE / "icons"
ICONS.mkdir(exist_ok=True)
C = "__ICON_COLOR__"


def svg(body):
    return (
        '<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" fill="none" '
        f'stroke="{C}" stroke-width="2" stroke-linecap="round" stroke-linejoin="round">{body}</svg>'
    )


icons = {
    "home": '<path d="M3 10.5 12 3l9 7.5"/><path d="M5 9.5V21h14V9.5"/><path d="M9.5 21v-6h5v6"/>',
    "track": '<circle cx="12" cy="12" r="9"/><path d="M12 8v8M8 12h8"/>',
    "trends": '<path d="M3 3v16a2 2 0 0 0 2 2h16"/><path d="M7 15l4-5 3.5 3L19 7"/><path d="M15.5 7H19v3.5"/>',
    "calendar": '<rect x="3.5" y="5" width="17" height="16" rx="2.5"/><path d="M3.5 10h17M8 3v4M16 3v4"/><path d="M7.5 14.5h2M11 14.5h2M14.5 14.5h2"/>',
    "profile": '<circle cx="12" cy="8" r="4"/><path d="M4.5 20.5c1.2-3.4 4-5 7.5-5s6.3 1.6 7.5 5"/>',
    "logout": '<path d="M9 21H6a2 2 0 0 1-2-2V5a2 2 0 0 1 2-2h3"/><path d="M16 17l5-5-5-5"/><path d="M21 12H9"/>',
    "eye": '<path d="M2.5 12S6 5.5 12 5.5 21.5 12 21.5 12 18 18.5 12 18.5 2.5 12 2.5 12Z"/><circle cx="12" cy="12" r="3"/>',
    "eye-off": '<path d="M4 4l16 16"/><path d="M10.6 6.1A9.8 9.8 0 0 1 12 5.5c6 0 9.5 6.5 9.5 6.5a17 17 0 0 1-3.3 3.9M6.6 8A16.4 16.4 0 0 0 2.5 12S6 18.5 12 18.5c1.5 0 2.9-.4 4.1-1"/>',
    "lock": f'<rect x="4.5" y="10.5" width="15" height="10" rx="2.5"/><path d="M8 10.5V7.5a4 4 0 0 1 8 0v3"/><circle cx="12" cy="15.5" r="1.4" fill="{C}" stroke="none"/>',
    "check": '<circle cx="12" cy="12" r="9"/><path d="M8.5 12.5l2.5 2.5 4.5-5"/>',
    "shield": '<path d="M12 3l7 2.5V11c0 4.8-3 8.2-7 10-4-1.8-7-5.2-7-10V5.5Z"/><path d="M9 11.8l2.2 2.2 3.8-4"/>',
    "activity": '<path d="M2.5 12h4l2.5-6 4 12 2.5-6h6"/>',
}
for name, body in icons.items():
    (ICONS / f"{name}.svg").write_text(svg(body), encoding="utf-8")

logo_svg = """<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 48 48">
<defs><linearGradient id="g" x1="0" y1="0" x2="1" y2="1">
<stop offset="0" stop-color="#0EA5B7"/><stop offset="0.55" stop-color="#2563EB"/><stop offset="1" stop-color="#4338CA"/>
</linearGradient></defs>
<rect x="1.5" y="1.5" width="45" height="45" rx="13" fill="url(#g)"/>
<path d="M24 39.5C15.5 32.8 9.8 27.9 9.8 21.6c0-4.4 3.1-7.4 7.1-7.4 2.9 0 5.5 1.6 7.1 4 1.6-2.4 4.2-4 7.1-4 4 0 7.1 3 7.1 7.4 0 6.3-5.7 11.2-14.2 17.9Z" fill="none" stroke="#FFFFFF" stroke-width="2.6" stroke-linejoin="round"/>
<path d="M15.5 24.5h4.2l1.8-3.6 2.6 6.4 1.9-2.8h6.5" fill="none" stroke="#FFFFFF" stroke-width="2.6" stroke-linecap="round" stroke-linejoin="round"/>
</svg>"""
(ICONS / "logo.svg").write_text(logo_svg, encoding="utf-8")


def make_ico():
    size = 512
    img = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    # diagonal teal -> blue -> indigo gradient clipped to a rounded tile
    stops = [(14, 165, 183), (37, 99, 235), (67, 56, 202)]
    solid = Image.new("RGB", (size, size))
    px = solid.load()
    for y in range(size):
        for x in range(size):
            t = (x + y) / (2.0 * (size - 1))
            seg = min(int(t * 2), 1)
            f = t * 2 - seg
            a, b = stops[seg], stops[seg + 1]
            px[x, y] = tuple(round(a[i] + (b[i] - a[i]) * f) for i in range(3))
    mask = ImageDraw.Draw(Image.new("L", (size, size), 0))
    tile = Image.new("L", (size, size), 0)
    ImageDraw.Draw(tile).rounded_rectangle([8, 8, size - 9, size - 9], radius=140, fill=255)
    img.paste(solid, (0, 0), tile)
    d = ImageDraw.Draw(img)
    s = size / 512.0
    # heart outline (parametric curve traced as a polyline)
    pts = []
    for i in range(181):
        t = i / 180 * 2 * math.pi
        hx = 16 * math.sin(t) ** 3
        hy = 13 * math.cos(t) - 5 * math.cos(2 * t) - 2 * math.cos(3 * t) - math.cos(4 * t)
        pts.append(((256 + hx * 6.4) * s, (268 - hy * 6.4) * s))
    d.line(pts + [pts[0]], fill=(255, 255, 255, 255), width=max(6, round(15 * s)), joint="curve")
    pulse = [(150, 256), (205, 256), (222, 222), (252, 300), (272, 256), (360, 256)]
    d.line([(x * s, y * s) for x, y in pulse], fill=(255, 255, 255, 255),
           width=max(6, round(15 * s)), joint="curve")
    img.save(BASE / "app_icon.ico", sizes=[(16, 16), (24, 24), (32, 32), (48, 48), (64, 64), (128, 128), (256, 256)])
    img.save(BASE / "app_icon.png")


make_ico()
print("icons:", sorted(p.name for p in ICONS.iterdir()))
print("ico size:", (BASE / "app_icon.ico").stat().st_size)
