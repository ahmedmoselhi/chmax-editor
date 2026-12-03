#pragma once

#include <QColor>
#include <QString>

struct Palette {
    QString window;
    QString panel;
    QString panelAlt;
    QString input;
    QString border;
    QString borderFocus;
    QString text;
    QString muted;
    QString accent;
    QString accentSoft;
    QString accentText;
    QString hover;
    QString selected;
    QString grid;
    QString danger;
    QString dangerSoft;
    QString success;
    QString warning;
    QString shadow;

    QColor color(const QString& name) const;
};

const Palette& themePalette(bool dark);
QString buildStyleSheet(bool dark, double scale = 1.0);
void applyTheme(bool dark, double scale);
