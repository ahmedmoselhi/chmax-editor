#include "theme.h"
#include <QColor>

namespace {
const Palette DARK_PALETTE{
    "#1b1b1f", "#242428", "#2d2d33", "#1f1f23", "#3d3d45", "#479ef5",
    "#f3f3f3", "#a7a7b0", "#479ef5", "#1f3a5f", "#ffffff", "#34343b",
    "#2b4a70", "#33333a", "#ff6b6b", "#3a2325", "#54d6a0", "#f0c05a", "#101014"};

const Palette LIGHT_PALETTE{
    "#f3f2f1", "#ffffff", "#f8f8f8", "#ffffff", "#d1d1d1", "#0f6cbd",
    "#242424", "#605e5c", "#0f6cbd", "#deecf9", "#ffffff", "#f0f0f0",
    "#cfe4fa", "#e1e1e1", "#c42b1c", "#fde7e9", "#107c10", "#9d5d00", "#d9d9d9"};
} // namespace

QColor Palette::color(const QString& name) const {
    if (name == "window") return QColor(window);
    if (name == "panel") return QColor(panel);
    if (name == "panelAlt") return QColor(panelAlt);
    if (name == "input") return QColor(input);
    if (name == "border") return QColor(border);
    if (name == "borderFocus") return QColor(borderFocus);
    if (name == "text") return QColor(text);
    if (name == "muted") return QColor(muted);
    if (name == "accent") return QColor(accent);
    if (name == "accentSoft") return QColor(accentSoft);
    if (name == "accentText") return QColor(accentText);
    if (name == "hover") return QColor(hover);
    if (name == "selected") return QColor(selected);
    if (name == "grid") return QColor(grid);
    if (name == "danger") return QColor(danger);
    if (name == "dangerSoft") return QColor(dangerSoft);
    if (name == "success") return QColor(success);
    if (name == "warning") return QColor(warning);
    if (name == "shadow") return QColor(shadow);
    return QColor(text);
}

const Palette& themePalette(bool dark) { return dark ? DARK_PALETTE : LIGHT_PALETTE; }
QString buildStyleSheet(bool, double) { return {}; }
void applyTheme(bool, double) {}
