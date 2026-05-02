# AnimLayerPro - Session Start

> **For AI Assistants**: Read this file first. It's the only file you need for most sessions.
> Update at the end of every session (3-5 min).

**Updated**: 2026-05-01

---

## Current State

**Phase 1B + 1C complete. UI cleanup pass done. Figure binding hardened. Diamond key markers on the block timeline. Plugin functional and deployed.**

The blend engine works: layers with per-bone per-channel f-curves, additive + override modes, body-part masks, mute/solo, weight sliders. Layer Edit Mode swaps timeline contents so users edit with DAZ's native tools and is now non-destructive (auto-imports base anim if missing, captures live scene pose so figure stays posed). Block timeline widget mirrors the main DAZ play range, has editable Range/Total/Frame/FPS spinboxes, draws white diamonds at every keyed frame (yellow when playhead is on a key) — distinct from DAZ's native shield-shaped keys. Layer rows have Photoshop-style polish: selected row highlights blue, name field is double-click rename, mute is an eye toggle, single-click anywhere selects. Bottom is consolidated to `+ New Layer` and `Bake to Timeline` (Up/Down/Delete/Rename are right-click context-menu items). Stale-handle figure binding fixed via `dzScene->findSkeleton(name)` re-resolution. DLL deployed at `C:\Program Files\DAZ 3D\DAZStudio4\plugins\AnimLayerPro.dll`.

No persistence yet (layers lost on scene close).

---

## What We Did Last Session (2026-05-01)

- **Block timeline mirrors main DAZ play range** — `setFrameRange(start, end)` fits to widget width on `playRangeChanged`; manual pan/zoom clears auto-fit until next play-range change.
- **Editable Range/Total/Frame/FPS spinboxes** above the timeline — `valueChanged(int)` + `keyboardTracking(false)` so Enter, focus-out, AND arrow-button clicks all commit immediately.
- **Bottom consolidation** — single row: `+ New Layer` + `Bake to Timeline`. New layers default to Override; Up/Down/Delete/Rename moved to right-click context menu.
- **Layer row polish** — blue highlight on selected row, frameless `QLineEdit` for double-click rename, eye-style mute (`●` visible / blank muted), single-click row selects.
- **Diamond key markers** on block timeline (`AnimLayer::keyedFrames()` aggregates unique frames; yellow on playhead-frame).
- **Edit-mode safety net** — `enterEditMode` now auto-imports base anim if missing (preserves DAZ-timeline keys), captures live scene pose so figure stays visually frozen at entry, hard-refuses if `getBoneCount() == 0`.
- **`QPointer<DzSkeleton>`** — fixed shutdown crash from dangling raw pointer to destroyed skeleton.
- **Figure-binding stale-handle bug** — `findBestSkeleton` now re-resolves through `dzScene->findSkeleton(name)` to grab the scene's authoritative live instance. Diagnosed via DazScriptServer (script saw 170 bones, our C++ saw 0 on same Genesis8_1Female).

---

## Next Up

1. **User validation** — keep testing edit/scrub/bake against the working bind.
2. **Persistence** — DzSimpleSceneData for DUF-embedded saves + JSON sidecar.
3. **Initial-bind reliability** — known issue (workaround: deselect/reselect on first pane open). Documented in TODO.md "Known Issues". Fix when it recurs after save/reload: walk `dzScene->getSkeletonList()` directly as primary resolution path.
4. **Animated layer weights** — weight curves over time (currently static slider).

---

## Don't Forget

- **`DzScene::getPrimarySelection()` can return a stale skeleton handle** in complex scenes — always re-resolve through `dzScene->findSkeleton(name)` for the live instance. Script (`Scene.findSkeleton(name)`) and C++ (`dzScene->findSkeleton(name)`) agree on the live one.
- **`QPointer<DzSkeleton>`** for figure pointers — auto-nulls on destruction so `isFigureValid()` is reliable during DAZ shutdown.
- **`setValueNoKey()` pattern** — disables `canAnimate()` before `setValue()` to prevent auto-key. Applied in `applyToScene()`.
- **Edit-mode entry order**: capture scene pose → auto-import base if missing → clear timeline → write layer → apply captured pose. Don't reorder without thinking.
- **`DzTime` is `typedef int`** in C++ SDK — no `.valueOf()`. Use `(double)` casts for frame calculations.
- **DazScriptServer (port 18811)** — invaluable for diagnosing C++/script discrepancies. `Scene.getNumSkeletons()`, `findSkeleton(name)`, hierarchy walks all work from script even when C++ gets stale handles.
- **Qt 4.8.1 only** — no QGraphicsView, no QtWidgets module. All custom painting via QPainter on QWidget.
- **Cache early-return** in `bindToFigure` requires `boneCount > 0` — without this guard, a stale 0-bone bind would never get retried.

---

## Files Most Likely Needed Next Session

| File | Why |
|------|-----|
| `src/AnimLayerPane.cpp` | `findBestSkeleton`, bind logic, edit-mode entry — the dense logic lives here |
| `src/AnimBlendEngine.cpp` | `enterEditMode`, `captureScenePose`, blend math |
| `src/BlockTimelineWidget.cpp` | Diamond key markers, fit-range, paint logic |
| `src/LayerRowWidget.cpp` | Rename inline-edit, eye-mute, selected-row highlight |
| `include/alp_types.h` | `AnimLayer` data model, `keyedFrames()` helper |
| `TODO.md` | Known Issues + Backlog (block-style layers backlog item from this session) |

---

## Need Deeper Context?

| File | When to read |
|------|-------------|
| [CLAUDE.md](CLAUDE.md) | Architecture, principles, shadow store design |
| [INDEX.md](INDEX.md) | Finding a file |
| [SCRATCHPAD.md](SCRATCHPAD.md) | Session journal — 2026-05-01 entry has full diagnosis of the figure-binding bug |
| [TODO.md](TODO.md) | Full task backlog + Known Issues |
| [UI_DESIGN.md](UI_DESIGN.md) | Full UI spec for the C++ plugin |
