# AnimLayerPro - Task Tracking

**Last Updated**: 2026-04-30

---

## Current Work

- [ ] **User validation of Phase 1B + 1C** — test blend engine, layer edit mode, block timeline widget in DAZ
- [ ] **Persistence** — DzSimpleSceneData for DUF-embedded saves, JSON sidecar backup

## Phase 1: Core C++ Plugin

### Phase 1A — Scaffold (COMPLETE)
- [x] Project scaffolding (CMakeLists.txt, plugin entry point, DzPane shell) [2026-04-24]
- [x] UI design pass — pane layout, layer-row widget, edit-mode banner, mask UX [2026-04-24]

### Phase 1B — Blend Engine + Layer Stack + Pane UI (COMPLETE)
- [x] Port shared code (BoneGroups, JCM toggle, G8/G9 detection) [2026-04-26]
- [x] Layer data model: `alp_types.h` with AnimLayer, FCurve, BoneKeyframe, 10 channels [2026-04-26]
- [x] Blend engine: additive + override modes with per-frame evaluation [2026-04-26]
- [x] Apply path with `setValueNoKey()` — disables canAnimate() to prevent auto-key pollution [2026-04-26]
- [x] Frame-change handler on `timeChanged` signal with scrub detection (200ms JCM re-enable) [2026-04-26]
- [x] Dirty-tracking fix — track last-applied pose, skip unchanged bones [2026-04-26]
- [x] Body part masks (9 regions via BoneGroups) [2026-04-26]
- [x] Layer weight slider, Solo/Mute per layer [2026-04-26]
- [x] Full pane UI: dynamic layer rows, edit-mode banner, bottom buttons [2026-04-26]
- [x] Layer Edit Mode: timeline swap (clear → write layer keys → user edits → capture back) [2026-04-26]
- [x] Import base animation (auto-create locked layer on figure bind) [2026-04-26]
- [x] Edit mode context pose: evaluateExcludingLayer() so figure stays posed during edit [2026-04-26]
- [x] Bake to DAZ timeline [2026-04-26]

### Phase 1C — Block Timeline Widget (COMPLETE)
- [x] BlockTimelineWidget: custom paintEvent with frame ruler, layer blocks, playhead [2026-04-30]
- [x] Interactions: click select, double-click edit, ruler scrub, wheel zoom, pan, keyboard [2026-04-30]
- [x] Visual states: muted/soloed/editing/weight display [2026-04-30]
- [x] Integration with AnimLayerPane (signals, frame sync, selection sync) [2026-04-30]

## Phase 2: Timeline Enhancements

- [ ] Drag blocks to reposition in time (shift all keyframes by frame offset)
- [ ] Drag block edges to trim/extend
- [ ] Keyframe tick marks inside blocks (draw at frames with actual keys)
- [ ] Custom layer colors (user-assigned)
- [ ] Playback range shading on timeline
- [ ] Animated layer weights (weight curve over time)
- [ ] Layer drag-reorder (currently Move Up/Down buttons)

## Phase 3: Persistence + Polish

- [ ] DzSimpleSceneData for DUF-embedded layer saves
- [ ] JSON sidecar backup
- [ ] Save/Load layer stacks as presets
- [ ] Copy/paste layers between figures
- [ ] Undo/redo support (DzUndoStackHold)

## Phase 4: Advanced Features

- [ ] Layer groups (folder-style grouping)
- [ ] Onion skinning per layer
- [ ] Morph support (blend shapes in layers, not just bones)
- [ ] Multi-select layers in timeline

## Known Issues (deferred — not blocking)

- [ ] **Initial bind sometimes lands on stale skeleton handle.** First pane open in a complex scene (many followers, geografts) can cache a 0-bone skeleton. Workaround: click off the figure then click back on — the next selection-change signal goes through `findBestSkeleton` and `findSkeleton(name)` returns the live instance with bones. Diagnosed 2026-05-01 (Fey Walk Cycle scene — 15 figures, 665 nodes; `Scene.getPrimarySelection()` returned a different DzFigure pointer than `Scene.findSkeleton("Genesis8_1Female")`, both with same name; primary-selection one had 0 bones, findSkeleton one had 170). If this recurs after save/reload, replace the `findSkeleton(name)` lookup in `findBestSkeleton` with a full `dzScene->getSkeletonList()` walk that picks any skeleton with bones whose name matches the candidate (or whose subtree contains the selected node).

## Backlog / Ideas

- [ ] Integration with Director (2D blend pad)
- [ ] Layer from aniMate clip import
- [ ] Layer from pose preset (.duf) import
- [ ] **AI-assisted inbetweening** — Gemini/Claude API for breakdown pose generation between keyframes. Clamp output against DSF rotation limits. Character-stat hook for biomech formulas.
- [ ] Extract `BoneGroups` to shared static lib (currently duplicated in PoseLayerPro, Director, AnimLayerPro = 3 copies)
- [ ] **Block-style layers (Animate2-flavored)** — give each layer explicit start / length / time scale / loop count / offset-within-block, keeping single-block-per-layer (still stacks like animation layers, but draggable / scalable / loopable as a unit). Big architectural change: keys become block-relative, evaluation clips to bounds + applies loop/scale, edit-mode and bake need updates, storage migration. Discussed 2026-05-01, deferred. Sketch a data model before any code.

---

## Recently Completed

### 2026-04-30
- [x] Phase 1C — Block timeline widget (design + implementation + integration)

### 2026-04-26
- [x] Phase 1B — Full blend engine, layer stack, pane UI, edit mode, import, bake

### 2026-04-24
- [x] Phase 1A — Project scaffold, UI design, POC validation (swap probe + perf test)

### 2026-04-22
- [x] Phase 0 — DazScript POC, agents, project creation
