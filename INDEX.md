# AnimLayerPro - File Reference

**Last Updated**: 2026-04-30

## Documentation

| File | Purpose | Status |
|------|---------|--------|
| `CLAUDE.md` | Project context and guidelines | Current |
| `SESSION_START.md` | Session resumption snapshot | Current |
| `SCRATCHPAD.md` | Development journal | Current |
| `TODO.md` | Task tracking and roadmap | Current |
| `INDEX.md` | This file reference | Current |
| `UI_DESIGN.md` | Full UI specification (pane layout, per-row controls, edit mode UX, persistence, defaults) | Current |

## DazScript Prototype Files (POC — validated, kept as reference)

| File | Purpose | Status |
|------|---------|--------|
| `AnimLayerPro_POC.dsa` | DazScript proof-of-concept: shadow store, f-curve eval, blend engine, action-menu UI, ~880 lines | Validated. Reference for blend math. |
| `AnimLayerPro_SwapProbe.dsa` | Validation script for Layer Edit Mode. Round-trip bit-exact (0 diffs over 4310 keys). | Validated. Swap-mode now ported to C++. |

## C++ Plugin Build System

| File | Purpose |
|------|---------|
| `CMakeLists.txt` | Root build config — platform detection, SDK paths, Qt 4.8. |
| `src/CMakeLists.txt` | Target config (AUTOMOC, source list, linked libs: dzcore, QtCore, QtGui, QtScript). |

## C++ Plugin Source

### Headers (`include/`)

| File | Purpose |
|------|---------|
| `include/alp_plugin.h` | Plugin registration macro (`CPP_PLUGIN_DEFINITION`). |
| `include/alp_version.h` | Version constants (`ALP_MAJOR/MINOR/REV/BUILD`, version `0.1.0`). |
| `include/alp_types.h` | Core data model: `BoneSnapshot`, `BoneKeyframe`, `FCurve`, `BlendMode`, `AnimLayer` struct with nested QMap curves, helper methods (`keyCount`, `frameMin`, `frameMax`). |
| `include/AnimBlendEngine.h` | Blend engine class: figure binding, layer CRUD, f-curve eval, blend (additive+override), apply-to-scene, edit mode (timeline swap), JCM toggle, bake. |
| `include/AnimLayerPane.h` | DzPane subclass: full pane with engine member, layer row list, edit banner, block timeline, bottom buttons, all slots. |
| `include/BoneGroups.h` | G8/G9 bone lists, 9 body regions, generation detection. Copied from PoseLayerPro. |
| `include/LayerRowWidget.h` | Per-layer row widget: mode badge, name, lock, weight slider, M/S/Edit/Mask buttons, key summary. |
| `include/BlockTimelineWidget.h` | NLE-style block timeline: custom paintEvent, frame ruler, layer blocks, playhead, zoom/pan/scrub. |

### Implementation (`src/`)

| File | Purpose |
|------|---------|
| `src/pluginmain.cpp` | DzPlugin entry point. Registers pane + action with GUIDs `f1e2d3c4-...` / `f2e3d4c5-...`. |
| `src/AnimLayerPane.cpp` | Full pane: buildUI, figure binding, frame-change handler (scrub detection, edit-mode context), all layer row slots, bottom button slots, timeline integration. |
| `src/AnimBlendEngine.cpp` | ~600 lines: `init()`, `importBaseAnimation()`, `evaluateAtFrame()`, `evaluateExcludingLayer()`, `applyToScene()` with `setValueNoKey()`, `enterEditMode()`/`exitEditMode()` (timeline swap), `bakeToDaz()`, JCM cache. |
| `src/BoneGroups.cpp` | Bone-to-group mapping, group labels, G8/G9 bone name lists. Copied from PoseLayerPro. |
| `src/LayerRowWidget.cpp` | Two-row layout per layer. All button clicks forwarded as indexed signals. |
| `src/BlockTimelineWidget.cpp` | ~380 lines: paintRuler/paintTracks/paintPlayhead, mouse/wheel/key handlers, coordinate transforms, hit testing, zoom anchoring. |

## Build Output

| Path | Purpose |
|------|---------|
| `build/lib/Release/AnimLayerPro.dll` | Built plugin DLL. Deploys to `C:\Program Files\DAZ 3D\DAZStudio4\plugins\`. |

## Related Projects

| Path | Purpose |
|------|---------|
| `../PoseLayerPro/` | C++ pose layering plugin — shared patterns (BlendEngine, BoneGroups, JCM toggle). |
| `../Director/` | Standalone C++ plugin — 2D blend pad (BlendPad QPainter pattern used as reference for BlockTimelineWidget). |
