# CHMax Editor

A desktop application (Linux and Windows x64) for reading and editing CHMax
set-top-box channel lists (`.chl`). It opens the concatenated-JSON format
produced by CHMax receivers, lets you browse and edit satellites, transponders,
channels and favourites, and writes the file back in the original layout so the
receiver accepts it.

The desktop UI is implemented natively in **C++ / Qt Quick (QML)**, reusing the
byte-exact C++ core. No Python runtime is required.

## Run

```bash
./run.sh                              # start the native editor (QML)
./run.sh /path/to/CHMax.chl          # open a list
./cpp/build/chmax-editor-qml /path/to/CHMax.chl
./run.sh --self-test                 # byte-exact round-trip self test
```

Requirements:

- `g++` with C++17 support and Qt 6 Core/Gui/Qml/Quick development/runtime
  packages, or the locally extracted Qt headers under `cpp/vendor/qt6`.
- Build with `cd cpp && ./build_qml.sh` (produces `cpp/build/chmax-editor-qml`
  and `cpp/build/core_test`).

Optional desktop integration: copy `com.github.ahmedmoselhi.CHMaxEditor.desktop` to
`~/.local/share/applications/` (the `Exec=` path points at this folder).

## Features

- **Qt Quick (QML) UI** — `cpp/qml/Main.qml`, native C++ core, no Python.
- **Multiple tabs** — open several channel lists at once; drag-and-drop `.chl`
  files. Opening a list creates a **Channels** tab by default.
- **Dedicated modes** — **Channels** (default), **Transponders**, **Favourites**
  with scoped sidebars (all / TV / radio / satellite / favourite / TP categories
  with counts; transponder satellites show orbital position).
- **Fast browsing** — 6,000+ channels load quickly. Click any column header to
  sort (arrow shows direction). Search across name, provider, frequency.
- **Transponder insight** — satellite name + orbital position
  (`Hot Bird (13.0 E)`); multistream (MS/ISID/TSN/PLS) and detected **T2-MI**
  (PG/PLP/PID) details.
- **Editing** — add/duplicate/delete, move, bulk flag changes
  (Lock/Skip/Hide), edit dialogs per type, multistream + T2-MI editing.
- **Safety** — undo/redo, validation, renumbering (TV/radio separate ranges),
  atomic save with backup.
- **Modern UI** — Office-style tabs/ribbon feel, light/dark themes, UI scale
  **60% … 300%**, resizable layout, readable typography, context menus,
  keyboard shortcuts, inspector panel, smooth transitions.
- **Export & reload** — export current view CSV; reload from disk.

## Windows build on Linux (Wine / Bottles)

The Windows x64 releases run under Wine and [Bottles](https://usebottles.com/).
Use `CHMaxEditor-Portable-x64-1.0.1.zip` rather than the installer (the
installer targets `Program Files` and asks for administrator rights):

1. Download and extract the portable zip.
2. In Bottles, open a bottle and click **Add Shortcut**, then select
   `chmax-editor.exe`.
3. Launch the shortcut. You can also double-click the exe from the bottle's
   drive from your file manager.

The portable build bundles the Qt runtime, the QML assets and the MSVC C++
runtime, so no `vcrun`/`dotnet` dependency has to be installed in the prefix.
It detects Wine at startup and disables its two decorative pulse animations,
which otherwise keep Wine busy repainting the whole window because Wine has no
vsync for them. If a particular runner still shows a black or empty window,
add `QT_QUICK_BACKEND=software` to the shortcut's environment variables to use
Qt's CPU renderer.

## Keyboard shortcuts

| Keys | Action |
| --- | --- |
| `Ctrl+O` / `Ctrl+N` | Open / new list |
| `Ctrl+S` / `Ctrl+Shift+S` | Save / save as |
| `F5` | Reload active list from disk |
| `Ctrl+Z` / `Ctrl+Y` | Undo / redo |
| `Ctrl+F` | Focus search |
| `Ctrl+D` | Duplicate selection |
| `Ctrl+E` | Edit selected row / export |
| `Delete` | Delete selection |
| `Ctrl+A` | Select all |

## File format notes

A `.chl` file is a stream of independent JSON objects, not a JSON array. The
first object is an `index` header with counts, followed by `fav`, `sat`, `tp`
and `ch` objects. Radio channels reuse indexes starting from 0, independently
of TV channels. The writer preserves the receiver's exact formatting
(two-space indentation, `"key" : value` spacing, inline object arrays and CRLF
after each closing brace). A round trip of the sample file is byte-identical.
The `index` counts are refreshed automatically on save.

## Native build

```bash
cd cpp
./build_qml.sh   # Qt Quick/QML app (the only build)
```

`build_qml.sh` compiles the C++ core (`json`, `chl`, `model`, `theme_stub`),
QML controller, runs `moc`, links the Qt Quick app, and builds `core_test`
for byte-exact self-testing.
