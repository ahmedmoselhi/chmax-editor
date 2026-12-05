.pragma library

// Shared palette for the CHMax Editor shell.  Keeping every colour in one
// place makes the light/dark switch a single lookup instead of scattered hex
// literals, and lets the QML layer stay purely declarative.

var dark = {
    bg0:        "#0d0e13",
    bg1:        "#101118",
    sidebar:    "#101117",
    panel:      "#161722",
    panelAlt:   "#1b1c29",
    panelHigh:  "#222334",
    border:     "#262838",
    borderSoft: "#1e2030",
    text:       "#eef0f8",
    muted:      "#9aa0b6",
    dim:        "#6b7086",
    accent:     "#6f6cf5",
    accentStrong: "#7d7afd",
    accent2:    "#00aee3",
    good:       "#3ddc97",
    warn:       "#f7b955",
    danger:     "#ff5f7e",
    selected:   "#202138",
    hover:      "#191a26",
    scrim:      "#000000",
    gradA:      "#7b78ff",
    gradB:      "#5c59e8"
}

var light = {
    bg0:        "#f2f3fa",
    bg1:        "#ffffff",
    sidebar:    "#f7f8fd",
    panel:      "#ffffff",
    panelAlt:   "#f2f3fb",
    panelHigh:  "#e9ebf7",
    border:     "#e0e3ef",
    borderSoft: "#ebedf6",
    text:       "#1b1d2b",
    muted:      "#646b82",
    dim:        "#969cb0",
    accent:     "#5b57e8",
    accentStrong: "#4a46d6",
    accent2:    "#0091c2",
    good:       "#16a36a",
    warn:       "#c98200",
    danger:     "#e23a5a",
    selected:   "#e8e8ff",
    hover:      "#f0f1fa",
    scrim:      "#000000",
    gradA:      "#6a66f2",
    gradB:      "#4f4bd4"
}

function palette(isDark) {
    return isDark ? dark : light
}
