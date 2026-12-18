# Changelog

## 1.2.1 — 2026-12-18

- Fix edit-dialog dropdowns showing blank instead of the channel/transponder
  values loaded from the .chl file (delegate property name collided with
  ComboBox.currentValue, forcing currentIndex to -1).

## 1.2.0 — 2026-12-18

- Show predefined-value channel and transponder parameters as dropdowns
  instead of free-text fields: Pol, FEC, Band, msTp, t2miPg, TVType,
  VideoType, Lock, Skip, Hide, CA and Service type (e.g. msTp/t2miPg 0/1/2).
- Decorate dropdown lists: selected item has accent text, bold weight,
  tinted background, accent border/left bar and a check mark.
- Use the same dropdown styling in the Multistream, T2-MI, Add Channel and
  Add Transponder dialogs (msTp, t2miPg, FEC, Service type).

## 1.1.9 — 2026-12-18

- Update preset model IDs to currently available free models:
  Cerebras -> `gpt-oss-120b`, OpenRouter -> `google/gemma-4-31b-it:free`,
  SambaNova -> `gpt-oss-120b`, NVIDIA NIM -> `google/gemma-3-4b-it`,
  ModelScope -> `Qwen/Qwen3.8-Flash-Next`.

## 1.1.8 — 2026-12-18

- Remove all paid provider presets (OpenAI, Anthropic, xAI, DeepSeek) from
  the AI preset dropdown; only free-tier/free-credit presets remain.

## 1.1.7 — 2026-12-18

- Update the Google Gemini preset model to `gemini-3.5-flash-lite`, the
  official replacement for the deprecated `gemini-2.5-flash`.
- Add two more free-tier Gemini presets: `gemini-hydrogen`
  (`gemini-4-hydrogen`) and `gemini-flash` (`gemini-3.8-flash`).

## 1.1.6 — 2026-12-18

- Update the DeepSeek preset model to `deepseek-flash`, which is available
  on the current DeepSeek API, instead of the retired `deepseek-chat`, and
  note that DeepSeek's official API has no free tier.
- Update the Groq preset model to `openai/gpt-oss-120b`, which is currently
  available on Groq, instead of the nonexistent `llama-3.3-70b-versatile`.

## 1.1.5 — 2026-12-18

- Fix the AI settings config path: `ai-agents.json` is now stored directly
  under `~/.config/CHMax/` (matching the other app config files) instead of
  the nested `~/.config/CHMax/CHMax Editor/` directory.
- Remove the stale duplicate `ai-agents.json` from the old nested path.

## 1.1.4 — 2026-12-17

- Make every dialog resizable, including the translation preview, by
  moving the bottom-right resize grip into a shared `DialogResizeGrip`
  component used by the default and custom footers.
- Add a shared styled scrollbar (`AppScrollBar`) and apply it to every
  scroll surface: combo popups, sidebar/category list, main table, details
  panel, AI settings agent list, translation preview list, LyngSat
  satellite/result views, validate and picon dialogs, the edit dialog, and
  the form dialogs (satellite, transponder, channel, multistream, T2-MI),
  whose content is now wrapped in a scroll view.
- Keep the dialog resize grip from overlapping footer buttons by moving
  the LyngSat footer buttons further from the right edge.

## 1.1.3 — 2026-12-17

- Show a visible styled vertical scrollbar on combo-box dropdown menus when
  the list overflows.
- Highlight the currently selected dropdown item with an accent background,
  accent border and bold accent text, and bind the hover/keyboard highlight
  state so moving through the list is clearly visible.

## 1.1.2 — 2026-12-17

- Fix blank rows in combo-box dropdown menus (including the AI agent preset
  list) by binding the item delegate label to the string-array `modelData`
  instead of an unset `text` field. Dropdown items now display with readable
  light text on the dark popup background and full-width hover highlight.

## 1.1.1 — 2026-12-17

- Do not pre-add a default AI agent on fresh profiles. Legacy 1.0.1
  settings are migrated only when a custom base URL, model or API key was
  actually configured; untouched defaults are discarded.
- Expand the AI agent preset dropdown to 27 entries, prioritising 19
  free-tier/free-credit translation providers: Google Gemini, Groq, Cerebras,
  Mistral AI, OpenRouter free models, SambaNova Cloud, NVIDIA NIM, GitHub
  Models, Cohere, Hugging Face, Cloudflare Workers AI, Zhipu GLM, SiliconFlow,
  Qwen DashScope, ModelScope, Together AI, Fireworks AI, Nebius AI Studio and
  Novita AI, followed by paid providers, local Ollama/LM Studio/llama.cpp and
  Custom.
- Show a clickable "Create an API key" link for the selected preset and for
  each configured agent card, opening the provider's API-key page in the
  browser. Cap the preset dropdown height so the longer list scrolls.

## 1.1.0 — 2026-12-17

- Refactor AI translation settings for multiple AI agents per session. Agents
  have their own base URL, model, API key and active toggle, and are stored
  with their API keys (mode 0600) in a local `ai-agents.json` file; legacy
  single-agent settings are migrated automatically.
- Add a provider preset dropdown with OpenAI, DeepSeek, Google Gemini, Groq,
  OpenRouter, Mistral AI, Anthropic Claude, xAI Grok, Together AI, Cerebras,
  Ollama, LM Studio and a custom OpenAI-compatible option.
- Try active agents in order during translation, switching to the next one
  when an agent hits its rate/free-tier limit or fails. Add a configurable
  retry limit per request and up/down ordering controls in the GUI. Both the
  settings dialog and the translation dialog show the active agent order.

## 1.0.1 — 2026-12-17

- Add AI translation of English/Latin channel names to Arabic using any
  OpenAI-compatible chat-completions service (configurable base URL, model
  and API key), with connection test, batched progress, an editable preview
  before applying, and Undo support.

## 1.0.0 — 2026-12-17

This version resets the project baseline to 1.0.0. The chronological list below
covers every commit from the initial commit through the Windows dialog and
installer fixes.

### 2026-12-03

- `216ee3d` — Modernize CHMax QML editor

### 2026-12-04

- `1eff106` — Fix multistream/T2-MI handling and improve editor UI
- `413c23b` — Fix channel sorting refresh, add sort options, polish UI
- `ee0011b` — Ignore leading spaces when sorting channels alphabetically
- `0a728ea` — Add Windows/Linux release packaging and fix cross-platform file dialogs

### 2026-12-05

- `5bc652e` — Update actions to latest versions; add workflow-runs cleanup
- `af69b53` — Set tag_name for softprops/action-gh-release v3 (requires a tag)
- `a03be2c` — Automatic tag creation (target_commitish); cleanup workflow manual trigger only
- `5580bdd` — AppImage: fix AppStream metadata, appstreamcli, and valid PNG .DirIcon
- `24df3b9` — Fix .deb basedir: package payload under ./usr with root ownership
- `ac75959` — AppStream: reverse-DNS component id, homepage, developer, content rating, and metainfo filename
- `21b249b` — Automatic incremental tag creation
- `44bdb24` — Fix app launch QML and menu icon
- `ae2ed06` — Fix Windows “no Qt platform plugin” in portable and setup builds
- `580ba94` — Trigger Release on push to any branch (not tags) and workflow_dispatch
- `f4c9377` — Rebuild the UI shell with Prism-inspired graphics
- `7d2c932` — Refresh inspector header when selection changes
- `c067277` — Add status-bar scale slider and increase the default scale
- `ad9cdb0` — Move tools into a menu and widen the scale range
- `d06c6d4` — Run under Wine and Bottles
- `81bb573` — Fix MSVC build and smoke-test the shipped layout
- `cad5c13` — Bundle the MSVC runtime explicitly
- `15916cd` — Add version.txt-driven versioning and set version to 1.0.1
- `d148cf7` — Make the Windows installer work without MUI2.nsi
- `0fe011b` — Remove unsupported UninstallPage usage from CI NSIS
- `23c7a4e` — Add resizable details and summary panels, hide the Windows console, and set version to 1.0.2
- `66d24f6` — Refine resizable panels, shortcut icon, and version 1.0.3
- `1b04ce0` — Fix details-panel resize direction, spacing, and horizontal scrolling; add Windows icon and version 1.0.4
- `c828ee5` — Use SW_SHOWNORMAL for NSIS shortcuts
- `0c1b7ef` — Revise validation logic

### 2026-12-06

- `bdd8212` — Fix favourite channel matching
- `dad77b5` — Polish installer and validation
- `8267ed3` — Fix mode summary and incremental release tags
- `11de0d1` — Bundle Qt in Linux packages and set version to 1.0.5
- `9b1eaa8` — Fix Linux bundle QML and Wayland loading

### 2026-12-14

- `b8bc735` — Add receiver picon support
- `3e1fa50` — Add Enigma2 picon conversion

### 2026-12-15

- `9dfc07b` — Fix CHMax/Forever picon naming convention
- `27e0843` — Add LyngSat picon download
- `0458e4f` — Skip placeholder images served by LyngSat
- `29afda3` — Make dialogs resizable and fix clipping at high UI scales
- `ade415f` — Add picon summary count and set version to 1.1.0
- `ce3dfee` — Fix LyngSat page-key formatting for Qt 6.5
- `9e1b93a` — Fix packaged DEB and RPM runtime consistency
- `1a7e7cb` — Make packaged builds use consistent Qt file dialogs
- `0270be9` — Set version to 1.1.1
- `9729474` — Use explicit Qt file dialogs in packaged builds
- `a203600` — Fix native file dialogs in DEB builds through the desktop portal
- `8e5880b` — Package DEB and RPM builds against system Qt for consistent behavior
- `4fbc71b` — Add QML module packages to DEB and RPM builds
- `ca71c84` — Install the full core QML module set in DEB and RPM builds
- `9ecdea6` — Copy AppStream metadata for AppImage linting
- `2c6f2b3` — Rename the desktop file to match the AppStream component ID

### 2026-12-16

- `10e078d` — Reduce Windows setup startup delay and add the first-run picons-folder prompt
- `d4aaece` — Add hover tooltips to edit-dialog parameters

### 2026-12-17

- `0664b34` — Fix Windows dialog resizing and installer startup
- Reset the application version to 1.0.0 and establish this changelog as the new baseline.
