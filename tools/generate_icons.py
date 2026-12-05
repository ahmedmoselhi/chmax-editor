#!/usr/bin/env python3
"""Generate the CHMax Editor icon assets.

The UI never draws icons in code: every glyph lives as an SVG source under
``cpp/qml/assets/icons/svg`` and is rasterised to PNG variants that QML loads
with ``Image``.  Keeping PNGs avoids a hard runtime dependency on the Qt SVG
image plugin while still giving crisp 2x/3x rendering on every platform.

Run from the repository root:

    python3 tools/generate_icons.py

Rasterisation uses ``cairosvg`` when available and falls back to Inkscape.
"""

from __future__ import annotations

import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
ASSETS = ROOT / "cpp" / "qml" / "assets"
SVG_DIR = ASSETS / "icons" / "svg"

# Variant name -> stroke colour.  The theme folder names match the lookups in
# Main.qml (dark, light, dark-accent, light-accent, white).
VARIANTS = {
    "dark": "#A6ACC4",
    "light": "#5A6176",
    "dark-accent": "#A9A6FF",
    "light-accent": "#5B57E8",
    "white": "#FFFFFF",
}

ICONS = {
    "add": '<path d="M12 5v14M5 12h14"/>',
    "search": '<circle cx="11" cy="11" r="7"/><path d="m20.5 20.5-4-4"/>',
    "open": '<path d="M3 7.5A2.5 2.5 0 0 1 5.5 5H9l2 2.5h7.5A2.5 2.5 0 0 1 21 10v8.5a2.5 2.5 0 0 1-2.5 2.5h-13A2.5 2.5 0 0 1 3 18.5z"/>',
    "save": '<path d="M5 3h11l5 5v13H5z"/><path d="M8 3v6h8V3"/><path d="M8 21v-7h8v7"/>',
    "save-as": '<path d="M5 3h9l4 4v6"/><path d="M8 3v5h6V3"/><path d="M5 21v-6M5 21h7"/><path d="m18 13 3 3-6 6h-3v-3z"/>',
    "undo": '<path d="M9 14 4 9l5-5"/><path d="M4 9h9.5A6.5 6.5 0 0 1 20 15.5V17"/>',
    "redo": '<path d="m15 14 5-5-5-5"/><path d="M20 9h-9.5A6.5 6.5 0 0 0 4 15.5V17"/>',
    "edit": '<path d="M12 20h9"/><path d="M16.5 3.5a2.12 2.12 0 0 1 3 3L8 18l-4 1 1-4z"/>',
    "duplicate": '<rect x="9" y="9" width="12" height="12" rx="2"/><path d="M5 15H4a2 2 0 0 1-2-2V4a2 2 0 0 1 2-2h9a2 2 0 0 1 2 2v1"/>',
    "delete": '<path d="M3 6h18"/><path d="M8 6V4h8v2"/><path d="m19 6-1 15H6L5 6"/><path d="M10 11v6M14 11v6"/>',
    "channels": '<rect x="2.5" y="7" width="19" height="14" rx="2.5"/><path d="m17 2-5 5-5-5"/>',
    "tv": '<rect x="2.5" y="6.5" width="19" height="13" rx="2.5"/><path d="M8 21h8M12 21v-1.5"/><path d="m10.5 9.5 4.5 2.9-4.5 2.9z"/>',
    "transponders": '<path d="M4 11a9 9 0 0 1 9-9"/><path d="M8 11a5 5 0 0 1 5-5"/><path d="M12 11a1 1 0 0 1 1-1"/><path d="m11 12-7 7"/><circle cx="6" cy="19" r="2.5"/>',
    "favourites": '<path d="m12 3 2.7 5.7 6.3.9-4.6 4.4 1.1 6.2L12 17.4 6.5 20.2l1.1-6.2L3 9.6l6.3-.9z"/>',
    "all": '<rect x="3" y="3" width="7" height="7" rx="1.6"/><rect x="14" y="3" width="7" height="7" rx="1.6"/><rect x="3" y="14" width="7" height="7" rx="1.6"/><rect x="14" y="14" width="7" height="7" rx="1.6"/>',
    "radio": '<circle cx="12" cy="12" r="2"/><path d="M8.2 8.2a5.4 5.4 0 0 0 0 7.6M15.8 8.2a5.4 5.4 0 0 1 0 7.6M5.2 5.2a9.6 9.6 0 0 0 0 13.6M18.8 5.2a9.6 9.6 0 0 1 0 13.6"/>',
    "satellite": '<path d="M4.5 15.5a11 11 0 0 1 11-11"/><path d="M8.5 15.5a7 7 0 0 1 7-7"/><path d="M12.5 15.5a3 3 0 0 1 3-3"/><path d="m11.5 16.5-7 7"/><circle cx="17" cy="18" r="2.2"/>',
    "sort-az": '<path d="M4 6h9M4 12h6M4 18h4"/><path d="M16 5h4l-4 5h4"/><path d="M18 14v7"/>',
    "sort-position": '<path d="M4 12h16"/><path d="M8 7l4-4 4 4M8 17l4 4 4-4"/>',
    "move-up": '<path d="M12 19V5"/><path d="m6 11 6-6 6 6"/>',
    "move-down": '<path d="M12 5v14"/><path d="m6 13 6 6 6-6"/>',
    "validate": '<path d="M12 22s8-4 8-10V5l-8-3-8 3v7c0 6 8 10 8 10z"/><path d="m8.8 12 2.2 2.2 4.4-4.6"/>',
    "export": '<path d="M12 3v12"/><path d="m7 10 5 5 5-5"/><path d="M4 21h16"/>',
    "reload": '<path d="M20.5 12a8.5 8.5 0 1 1-2.5-6"/><path d="M20.5 3.5V9H15"/>',
    "renumber": '<path d="M3.5 5h1.2v4M3.2 9h2"/><path d="M3.4 14h1.8L3.6 17h1.8"/><path d="M9 6h11M9 12h11M9 18h11"/>',
    "multistream": '<path d="m12 2 9 5-9 5-9-5z"/><path d="m3 12 9 5 9-5"/><path d="m3 17 9 5 9-5"/>',
    "t2mi": '<circle cx="12" cy="12" r="2"/><path d="M8.5 8.5a5 5 0 0 0 0 7M15.5 8.5a5 5 0 0 1 0 7M5.6 5.6a9 9 0 0 0 0 12.8M18.4 5.6a9 9 0 0 1 0 12.8"/>',
    "wrench": '<path d="M14.7 6.3a1 1 0 0 0 0 1.4l1.6 1.6a1 1 0 0 0 1.4 0l3.77-3.77a6 6 0 0 1-7.94 7.94l-6.91 6.91a2.12 2.12 0 0 1-3-3l6.91-6.91a6 6 0 0 1 7.94-7.94l-3.76 3.76z"/>',
    "settings": '<circle cx="12" cy="12" r="3"/><path d="M19.4 15a1.7 1.7 0 0 0 .34 1.87l.06.06a2 2 0 1 1-2.83 2.83l-.06-.06a1.7 1.7 0 0 0-1.87-.34 1.7 1.7 0 0 0-1 1.55V21a2 2 0 1 1-4 0v-.09a1.7 1.7 0 0 0-1.11-1.55 1.7 1.7 0 0 0-1.87.34l-.06.06a2 2 0 1 1-2.83-2.83l.06-.06a1.7 1.7 0 0 0 .34-1.87 1.7 1.7 0 0 0-1.55-1H3a2 2 0 1 1 0-4h.09a1.7 1.7 0 0 0 1.55-1.11 1.7 1.7 0 0 0-.34-1.87l-.06-.06a2 2 0 1 1 2.83-2.83l.06.06a1.7 1.7 0 0 0 1.87.34H9a1.7 1.7 0 0 0 1-1.55V3a2 2 0 1 1 4 0v.09a1.7 1.7 0 0 0 1 1.55 1.7 1.7 0 0 0 1.87-.34l.06-.06a2 2 0 1 1 2.83 2.83l-.06.06a1.7 1.7 0 0 0-.34 1.87V9a1.7 1.7 0 0 0 1.55 1H21a2 2 0 1 1 0 4h-.09a1.7 1.7 0 0 0-1.51 1z"/>',
    "sun": '<circle cx="12" cy="12" r="4"/><path d="M12 2v2M12 20v2M4.9 4.9l1.4 1.4M17.7 17.7l1.4 1.4M2 12h2M20 12h2M4.9 19.1l1.4-1.4M17.7 6.3l1.4-1.4"/>',
    "moon": '<path d="M21 12.8A9 9 0 1 1 11.2 3a7 7 0 0 0 9.8 9.8z"/>',
    "minimize": '<path d="M5 12h14"/>',
    "maximize": '<rect x="4" y="4" width="16" height="16" rx="2"/>',
    "restore": '<rect x="7" y="7" width="13" height="13" rx="2"/><path d="M5 17H4a1 1 0 0 1-1-1V4a1 1 0 0 1 1-1h12a1 1 0 0 1 1 1v1"/>',
    "close": '<path d="m6 6 12 12M18 6 6 18"/>',
    "chevron-down": '<path d="m6 9 6 6 6-6"/>',
    "chevron-up": '<path d="m6 15 6-6 6 6"/>',
    "chevron-right": '<path d="m9 6 6 6-6 6"/>',
    "sort": '<path d="M7 4v16M3 8l4-4 4 4"/><path d="M17 20V4M13 16l4 4 4-4"/>',
    "filter": '<path d="M22 3H2l8 9.5V19l4 2v-8.5z"/>',
    "more": '<circle cx="5" cy="12" r="1.2"/><circle cx="12" cy="12" r="1.2"/><circle cx="19" cy="12" r="1.2"/>',
    "sparkles": '<path d="m11.5 3 1.7 4.4L17.6 9l-4.4 1.6L11.5 15 9.8 10.6 5.4 9l4.4-1.6z"/><path d="m18.5 14 .9 2.1 2.1.9-2.1.9-.9 2.1-.9-2.1-2.1-.9 2.1-.9z"/>',
    "check": '<path d="m5 13 4 4L19 7"/>',
    "check-circle": '<circle cx="12" cy="12" r="9"/><path d="m8.4 12 2.6 2.6 4.6-5.2"/>',
    "info": '<circle cx="12" cy="12" r="9"/><path d="M12 11v5M12 8h.01"/>',
    "lock": '<rect x="4" y="10" width="16" height="11" rx="2"/><path d="M8 10V7a4 4 0 0 1 8 0v3"/>',
    "broadcast": '<circle cx="12" cy="12" r="2"/><path d="M7.8 7.8a6 6 0 0 0 0 8.4M16.2 7.8a6 6 0 0 1 0 8.4M4.9 4.9a10 10 0 0 0 0 14.2M19.1 4.9a10 10 0 0 1 0 14.2"/>',
    "file": '<path d="M6 2h8l5 5v15H6z"/><path d="M14 2v5h5"/>',
    "copy": '<rect x="9" y="9" width="12" height="12" rx="2"/><path d="M5 15H4a2 2 0 0 1-2-2V4a2 2 0 0 1 2-2h9a2 2 0 0 1 2 2v1"/>',
    "external": '<path d="M14 3h7v7"/><path d="M21 3 10 14"/><path d="M21 14v6a1 1 0 0 1-1 1H4a1 1 0 0 1-1-1V4a1 1 0 0 1 1-1h6"/>',
    "folder": '<path d="M3 7a2 2 0 0 1 2-2h4l2 2h8a2 2 0 0 1 2 2v9a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2z"/>',
    "gauge": '<path d="M4 17a9 9 0 1 1 16 0"/><path d="m12 13 4-4"/><circle cx="12" cy="14" r="1.4"/>',
    "clock": '<circle cx="12" cy="12" r="9"/><path d="M12 7v5l3.2 2"/>',
    "signal": '<rect x="3" y="13" width="3.4" height="8" rx="1.1"/><rect x="8.2" y="9" width="3.4" height="12" rx="1.1"/><rect x="13.4" y="5" width="3.4" height="16" rx="1.1"/><rect x="18.6" y="2" width="3.4" height="19" rx="1.1"/>',
    "database": '<ellipse cx="12" cy="5.5" rx="8" ry="3"/><path d="M4 5.5v13c0 1.7 3.6 3 8 3s8-1.3 8-3v-13"/><path d="M4 12c0 1.7 3.6 3 8 3s8-1.3 8-3"/>',
    "pin": '<path d="M12 21s7-5.4 7-11a7 7 0 0 0-14 0c0 5.6 7 11 7 11z"/><circle cx="12" cy="10" r="2.6"/>',
    "arrow-right": '<path d="M4 12h16"/><path d="m14 6 6 6-6 6"/>',
    "eye": '<path d="M2 12s3.8-6.5 10-6.5S22 12 22 12s-3.8 6.5-10 6.5S2 12 2 12z"/><circle cx="12" cy="12" r="2.8"/>',
    "layers": '<path d="m12 2 9 5-9 5-9-5z"/><path d="m3 12 9 5 9-5"/><path d="m3 17 9 5 9-5"/>',
}

SVG_TEMPLATE = """<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" width="24" height="24">
  <g fill="none" stroke="{color}" stroke-width="1.7" stroke-linecap="round" stroke-linejoin="round">
    {body}
  </g>
</svg>
"""

LOGO_SVG = """<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 128 128" width="128" height="128">
  <defs>
    <linearGradient id="g" x1="0" y1="0" x2="1" y2="1">
      <stop offset="0" stop-color="#7B78FF"/>
      <stop offset="0.55" stop-color="#6360F0"/>
      <stop offset="1" stop-color="#4A47C9"/>
    </linearGradient>
    <linearGradient id="shine" x1="0" y1="0" x2="0" y2="1">
      <stop offset="0" stop-color="#FFFFFF" stop-opacity="0.28"/>
      <stop offset="1" stop-color="#FFFFFF" stop-opacity="0"/>
    </linearGradient>
  </defs>
  <rect x="2" y="2" width="124" height="124" rx="30" fill="url(#g)"/>
  <rect x="2" y="2" width="124" height="60" rx="30" fill="url(#shine)"/>
  <g fill="none" stroke="#FFFFFF" stroke-width="5" stroke-linecap="round">
    <circle cx="64" cy="64" r="6.5" fill="#FFFFFF" stroke="none"/>
    <path d="M48.5 48.5a22 22 0 0 0 0 31M79.5 48.5a22 22 0 0 1 0 31"/>
    <path d="M38 38a37 37 0 0 0 0 52M90 38a37 37 0 0 1 0 52" opacity="0.62"/>
  </g>
</svg>
"""

EMPTY_SVG = """<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 360 250" width="360" height="250">
  <defs>
    <radialGradient id="glow" cx="0.5" cy="0.5" r="0.5">
      <stop offset="0" stop-color="#6360F0" stop-opacity="0.18"/>
      <stop offset="1" stop-color="#6360F0" stop-opacity="0"/>
    </radialGradient>
  </defs>
  <circle cx="180" cy="124" r="104" fill="url(#glow)"/>
  <g fill="none" stroke-linecap="round" stroke-linejoin="round">
    <ellipse cx="180" cy="128" rx="118" ry="44" stroke="#4C4F78" stroke-width="2" stroke-dasharray="4 8" opacity="0.8"/>
    <path d="M138 150a50 50 0 0 1 50-50" stroke="#7D7AFD" stroke-width="5"/>
    <path d="M148 150a40 40 0 0 1 40-40" stroke="#6A67F2" stroke-width="5" opacity="0.72"/>
    <path d="M158 150a30 30 0 0 1 30-30" stroke="#565AC4" stroke-width="5" opacity="0.45"/>
    <circle cx="188" cy="100" r="6" fill="#00AEE3" stroke="none"/>
    <path d="m188 100 40 40" stroke="#00AEE3" stroke-width="5"/>
    <circle cx="234" cy="146" r="4" fill="#7D7AFD" stroke="none"/>
    <circle cx="78" cy="72" r="3.2" fill="#7D7AFD" stroke="none"/>
    <circle cx="292" cy="88" r="2.6" fill="#00AEE3" stroke="none"/>
    <circle cx="112" cy="196" r="2.4" fill="#00AEE3" stroke="none"/>
    <path d="M58 182h14M52 194h26" stroke="#4C4F78" stroke-width="3"/>
  </g>
</svg>
"""


def render(svg_text: str, out: Path, width: int) -> None:
    out.parent.mkdir(parents=True, exist_ok=True)
    try:
        import cairosvg  # type: ignore

        cairosvg.svg2png(bytestring=svg_text.encode("utf-8"), write_to=str(out), output_width=width, output_height=width)
        return
    except ImportError:
        pass
    inkscape = shutil.which("inkscape")
    if not inkscape:
        sys.exit("Need cairosvg (pip install cairosvg) or Inkscape to rasterise icons")
    tmp = out.with_suffix(".tmp.svg")
    tmp.write_text(svg_text, encoding="utf-8")
    subprocess.run(
        [inkscape, str(tmp), "--export-type=png", f"--export-filename={out}", f"--export-width={width}", f"--export-height={width}"],
        check=True,
        stdout=subprocess.DEVNULL,
        stderr=subprocess.DEVNULL,
    )
    tmp.unlink(missing_ok=True)


def main() -> None:
    SVG_DIR.mkdir(parents=True, exist_ok=True)
    for name, body in ICONS.items():
        (SVG_DIR / f"{name}.svg").write_text(SVG_TEMPLATE.format(color="#A6ACC4", body=body), encoding="utf-8")
        for variant, colour in VARIANTS.items():
            svg = SVG_TEMPLATE.format(color=colour, body=body)
            render(svg, ASSETS / "icons" / variant / f"{name}.png", 64)

    brand = ASSETS / "brand"
    brand.mkdir(parents=True, exist_ok=True)
    (brand / "logo.svg").write_text(LOGO_SVG, encoding="utf-8")
    render(LOGO_SVG, brand / "logo.png", 256)

    (ASSETS / "illustrations").mkdir(parents=True, exist_ok=True)
    (ASSETS / "illustrations" / "empty.svg").write_text(EMPTY_SVG, encoding="utf-8")
    # Non-square illustration: render with its natural aspect ratio.
    try:
        import cairosvg  # type: ignore

        cairosvg.svg2png(bytestring=EMPTY_SVG.encode("utf-8"), write_to=str(ASSETS / "illustrations" / "empty.png"), output_width=360, output_height=250)
    except ImportError:
        render(EMPTY_SVG, ASSETS / "illustrations" / "empty.png", 360)

    # Keep the desktop icon in sync with the in-app brand mark.
    (ROOT / "cpp" / "assets" / "chmax.svg").write_text(LOGO_SVG, encoding="utf-8")
    print(f"generated {len(ICONS)} icons x {len(VARIANTS)} variants, brand mark and empty illustration")


if __name__ == "__main__":
    main()
