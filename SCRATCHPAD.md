# AnimLayerPro - Development Journal

Purpose: Long-form decision records, experiment logs, and session notes. Newest entries at top.

---

## Session: 2026-05-01 (UI cleanup + figure-binding stale-handle fix)

### What We Did
- **Timeline mirrors main DAZ play range**: `BlockTimelineWidget::setFrameRange(start, end)` fits the play range to widget width on `playRangeChanged` signal; `resizeEvent`/`showEvent` re-apply; manual pan/zoom clears the auto-fit flag so user view sticks until next play-range change.
- **Editable info strip**: Range start/end, Total, Frame, FPS as `QSpinBox` widgets above the block timeline. Use `valueChanged(int) + keyboardTracking(false)` so Enter/focus-out AND arrow-button clicks commit immediately (without firing per-keystroke).
- **Bottom-row consolidation**: 3 button rows → 1 row (`+ New Layer` left, `Bake to Timeline` right). New layers default to Override (Photoshop pattern — no premature mode decision; flip via OVR/ADD toggle on the row). `Up/Down/Delete/Rename` moved to layer-row right-click context menu.
- **Layer row polish**: selected row highlights blue (`#3D5A80` background, bold name); `M` button → `●` Photoshop-eye (hidden when muted); name field is now a frameless read-only `QLineEdit` that becomes editable on double-click; single-click anywhere on the row selects it.
- **Diamond key markers** on block timeline (`AnimLayer::keyedFrames()` aggregates unique frames across all bones/channels; white diamonds with dark stroke; yellow when playhead is on a key — distinct from DAZ's downward-pentagon shield keys).
- **QPointer-protected skeleton ptr**: shutdown crash from dangling `m_skeleton` raw pointer fixed by switching to `QPointer<DzSkeleton>` — `isFigureValid()` now correctly returns false when the figure is destroyed during DAZ teardown, so the destructor's edit-mode/JCM cleanup branch is correctly skipped instead of dereferencing dead memory.
- **Edit mode safety net**: auto-imports base animation if no locked base layer exists (preserves DAZ-timeline keys before `clearAllTimelineKeys` would destroy them); captures live scene pose via new `AnimBlendEngine::captureScenePose()` and applies it on enter so figure stays visually frozen at entry frame instead of snapping to rest pose; hard guard refuses Edit if `getBoneCount() == 0` with a clear status message.
- **Stale-handle figure-binding bug**: in complex scenes (Fey Walk Cycle: 15 figures, 665 nodes), `qobject_cast<DzSkeleton*>(getPrimarySelection())` returned a DzFigure pointer with same name as the live figure but `getAllBones()` returned 0 bones (script confirmed live figure had 170 bones via `Scene.findSkeleton(name)`). Script test showed `selectionEqualsByName: false` — primary selection and `findSkeleton(name)` were *different objects*. Fix: `findBestSkeleton()` now resolves the candidate from primary selection, then re-resolves through `dzScene->findSkeleton(candidate->getName())` to grab the scene's authoritative live instance. Also fixed cache-staleness: bind early-return now requires `boneCount > 0` so a previously-cached 0-bone bind gets re-tried.

### Diagnosed via DazScriptServer (port 18811)
The figure-binding mystery was unsolvable from C++ alone — diagnostic status messages reported "0 bones on Genesis8_1Female | scene skels (1): Genesis8_1Female=0", but the same scene viewed via DazScript reported `Scene.getNumSkeletons() == 15`, all 15 with bones, Fey itself with 170 bones / 23 children. The C++/script discrepancy on the same global `dzScene` strongly suggests a stale handle returned by `getPrimarySelection()` rather than a build/SDK issue. Proven by re-resolving via `findSkeleton(name)`.

### Known Issue (Deferred)
Initial bind on pane-open can still land on the stale handle (workaround: deselect/reselect the figure). Documented in TODO.md "Known Issues" — fix is to walk `dzScene->getSkeletonList()` directly as the primary resolution path. Defer until it recurs after save/reload.

---

## Session: 2026-04-30 (Phase 1B complete + Phase 1C block timeline)

### What We Did
- **Phase 1B — Full blend engine + layer stack + pane UI** (completed across prior sessions, summarized here):
  - Created `alp_types.h` (BoneSnapshot, BoneKeyframe, FCurve, BlendMode, AnimLayer with nested QMap curves)
  - Created `AnimBlendEngine.h/.cpp` (~600 lines): figure binding, layer CRUD, f-curve eval (binary search + linear interp), additive/override blend, `evaluateAtFrame()`, `evaluateExcludingLayer()`, `applyToScene()` with dirty tracking, import base animation, edit mode (timeline swap), JCM toggle, bake
  - Created `LayerRowWidget.h/.cpp`: per-layer row with mode badge, name, lock icon, weight slider, M/S/Edit/Mask buttons, key summary
  - Rewrote `AnimLayerPane.h/.cpp`: full pane with buildUI, all slots (mode/weight/mute/solo/edit/lock/mask/select), edit-mode banner, bottom buttons (add/move/delete/rename/bake), frame-change handler with scrub detection (200ms idle → JCM re-enable)
  - Copied `BoneGroups.h/.cpp` from PoseLayerPro (G8+G9 bone lists, 9 body regions)
  - User fixes: `setValueNoKey()` helper (disables `canAnimate()` during programmatic `setValue()` to prevent auto-key), destructor safety (disconnect signals before cleanup, guard dangling skeleton)
  - Edit mode context pose: `evaluateExcludingLayer()` blends all layers except the editing one, applied during `enterEditMode()` and `onTimeChanged()` so figure stays posed instead of dropping to rest
- **aniMate2 investigation** — explored cannibalization. Confirmed closed-source DLL (1.8MB), proprietary `.gfa` binary format (`ani+` magic header), zero APIs in DAZ SDK. Conclusion: build visual block concept from scratch.
- **Phase 1C — Block timeline widget** (designed and implemented this session):
  - Created `BlockTimelineWidget.h/.cpp` (~380 lines): custom QWidget with `paintEvent()` rendering
  - Frame ruler with auto-scaling tick intervals (`niceTickInterval()` picks round numbers based on zoom)
  - Colored blocks per layer: Override = warm orange (180,100,50), Additive = steel blue (70,130,180)
  - Red playhead line + triangle, synced to DAZ's `timeChanged` signal
  - Interactions: click block to select, double-click to enter edit mode, ruler click/drag to scrub, wheel zoom (anchored at cursor), middle-drag pan, arrow keys, +/- zoom, F fit-all, Home reset
  - Visual states: muted=alpha 80, soloed=lighter(130), editing layer=yellow border, other layers during edit=alpha 60, weight bar at block bottom
  - Integrated into AnimLayerPane: sits between edit banner and layer scroll area, connected via 3 signals (layerSelected, layerEditRequested, frameChanged)

### Decisions Made
- **Block timeline complements layer list** — doesn't replace it. Layer list handles detailed controls (weight slider, mask popup, etc.), timeline gives visual overview of where keyframes sit in time.
- **Read-only const pointer** — BlockTimelineWidget holds `const AnimBlendEngine*`, never modifies engine. All user actions communicated back via signals to AnimLayerPane slots.
- **No QGraphicsScene** — Qt 4.8's QGraphicsView is too heavy and buggy. Custom `paintEvent()` with QPainter is the right approach (same pattern as Director's BlendPad).

### Gotchas / Learnings
- `DzTime` is `typedef int` in C++ SDK, not a JS object — no `.valueOf()` method. Use `(double)` casts for frame calc.
- `DzTimeRange` uses `getStart()`/`getEnd()` accessor methods, not public members.
- `setValueNoKey()` pattern: temporarily disable `canAnimate()` before `setValue()` to prevent auto-key pollution during programmatic updates. Critical for the apply path.

### Files Created
- `include/alp_types.h` — core data model
- `include/AnimBlendEngine.h` + `src/AnimBlendEngine.cpp` — blend engine
- `include/LayerRowWidget.h` + `src/LayerRowWidget.cpp` — layer row widget
- `include/BoneGroups.h` + `src/BoneGroups.cpp` — copied from PoseLayerPro
- `include/BlockTimelineWidget.h` + `src/BlockTimelineWidget.cpp` — block timeline widget (new this session)

### Files Modified
- `include/AnimLayerPane.h` — full rewrite (Phase 1B) + added `BlockTimelineWidget* m_timeline` member + `onTimelineFrameChanged` slot (Phase 1C)
- `src/AnimLayerPane.cpp` — full rewrite (Phase 1B) + integrated timeline widget in buildUI, connected signals, added frame/selection sync (Phase 1C)
- `src/CMakeLists.txt` — added all new source files

---

## Session: 2026-04-24 (evening — UI design + Phase 1A scaffold)

### What We Did
- **Resolved UI design** — committed all decisions to `UI_DESIGN.md`. Per-row controls limited to Mute/Solo/Edit (user simplification — no top-level Lock button); auto-base-layer is locked-by-default with a small icon toggle next to the name; multi-figure auto-switches on selection (Director's `m_figureStore` pattern); persistence is DUF-embedded primary + JSON sidecar backup; new layers default to Additive 100%; in edit mode other rows dim to ~40% opacity.
- **No "active layer" concept** — confirmed simplification from PoseLayerPro. The Edit button per-row replaces the need for an active-layer pointer. No Capture/Record button either; in edit mode users use DAZ's native key-creation tools since the timeline is showing that layer's keys.
- **Built Phase 1A scaffold** (~280 lines, 7 files): root `CMakeLists.txt` (copied from PLP, project renamed, dropped `QtOpenGL` since no Onion Skin in this project), `src/CMakeLists.txt` (3-file source list), `include/alp_plugin.h` + `include/alp_version.h` (renamed from `plp_*`, version `0.1.0`), `include/AnimLayerPane.h` + `src/AnimLayerPane.cpp` (DzPane subclass with figure-label that live-updates on `primarySelectionChanged`, plus placeholder QLabel), `src/pluginmain.cpp` (plugin registration with NEW GUIDs: `f1e2d3c4-...` and `f2e3d4c5-...` — distinct from PLP's `a1b2c3d4-...` and Director's `a1b2c3d4-...e5f6...ef0123456789`).
- **CMake configure + build** — first attempt with `Visual Studio 18 2026` failed (machine has VS 2022 only — the SESSION_START "VS 2026" note in PLP was from the home PC). Reconfigured with `Visual Studio 17 2022`, build succeeded. Updated PLP `SESSION_START.md` to note that VS generator depends on the machine.
- **Build hit one bug** — `DzPane::addWidget()` doesn't exist; DzPane IS a QWidget so the layout goes via `setLayout()` directly on `this`, no child root widget needed. Fix was 2-line.
- **Deployed and confirmed working** — DLL copied to `C:\Program Files\DAZ 3D\DAZStudio4\plugins\AnimLayerPro.dll`, user verified pane appears under Window > Panes (Tabs), figure label live-updates on selection (screenshot showing "Finn" header). Toolchain is end-to-end solid.

### Decisions Made
- **`DzPane` content pattern**: `setLayout(layout)` on `this`, NOT `setWidget(child)` or `addWidget(child)`. PLP's pattern, now also AnimLayerPro's.
- **GUID space for AnimLayerPro**: starts with `f1...`/`f2...` to be visibly distinct from PLP (`a1...`/`b2...`/`c3...`/`d4...`/`e5...`) and Director (`a1...e5f6...ef0123456789`). No collision risk even with future expansion.
- **Phase 1B scope**: the next deliverable is layer types + blend engine + auto-key-disabling apply path. Persistence and full UI come later (1C and 1D). Don't try to do it all at once.

### Gotchas / Learnings
- **VSCode IntelliSense reports phantom errors** for DAZ SDK headers because it doesn't see CMake's include paths. Per PLP's docs, ignore them — only the `cmake --build` output matters. (Confirmed: IDE showed 5 errors that all resolved at compile time.)
- **VS generator differs by machine** — home PC has VS 2026, this work PC has VS 2022. Run `cmake --help | grep "Visual Studio"` and look for the `*` to see the default.
- **`DzPane` documentation gap** — DAZ SDK docs aren't great. The way to set content is `setLayout()` on `this` (the DzPane subclass IS a QWidget). Ground truth is PLP's `PoseLayerPane.cpp` line 184: `setLayout(outerLayout)`.

### Files Created
- `UI_DESIGN.md` — full UI spec (pane layout, per-row controls, edit mode mechanics, persistence, defaults, deferred items)
- `CMakeLists.txt`, `src/CMakeLists.txt` — build config
- `include/alp_plugin.h`, `include/alp_version.h` — plugin macros + version constants
- `include/AnimLayerPane.h`, `src/AnimLayerPane.cpp` — pane skeleton
- `src/pluginmain.cpp` — plugin registration

### Files Modified (this session, evening)
- `../PoseLayerPro/SESSION_START.md` — updated VS generator note to mention machine variation

### Next Deliverable
**Phase 1B** — port the POC's blend engine to C++. Layer/FCurve/Key data structures (`alp_types.h`), blend math (additive + override + masks), per-frame apply path wrapped in `DzScene::setAutoKeyFrame(false)`. Copy BoneGroups + JCM toggle from PoseLayerPro (third copy — extracts to a shared lib at some point but not now).

---

## Session: 2026-04-24 (afternoon — playback perf test via MCP)

### What We Did
- **Wired up DazScriptServer + vangard-daz-mcp** — fixed stale `joshr` username path in `.mcp.json`, restarted Claude Code. Claude now drives DAZ directly via the HTTP bridge on port 18811. Massive iteration-speed win.
- **Bootstrapped the POC headlessly** — used `DzFile` + `eval()` inside `daz_execute` to load `AnimLayerPro_POC.dsa` source minus the modal dialog. `ALP_Store` and all functions become available without UI blocking.
- **Ran the playback perf test programmatically** — created Layer 1 (base import, 2270 keys), Layer 2 (override with one constant pose on `lShldrBend`), scrubbed all 32 frames, measured eval + apply per frame.

### Key Findings (decisive — POC validation done)

**1. Eval is fast enough for shipping.** F-curve interpolation across 2 layers × 170 bones × 6 channels averaged **0.66ms/frame** in DazScript. The shadow-store + blend-math architecture is fundamentally sound.

**2. Apply is 80x slower than it should be — but not because of blend cost.** Avg apply: **53.84ms/frame**. The cost isn't blend math, it's **DAZ's auto-key keyframe creation** firing on every `setValue()`. After 32 frames of scrubbing, the timeline gained **574 stray keyframes** (2270 → 2844).

**3. Auto-key cannot be disabled from DazScript.** Probed exhaustively:
- `Scene.setAutoKeyFrame()`, `Scene.setAutoKey()`, `Scene.autoKey`, `App.getAutoKey()`, etc. — none exposed
- No "Auto Key Frame" entry in DAZ's action manager (~870 actions enumerated, only 32 contain "key" or "auto", none toggle auto-key)
- `DzFloatProperty.setRawValue(float)` exists but **also creates keyframes** — the script binding routes through the keyframe hook regardless of name
- User confirmed UI toggle isn't accessible either

**4. Dirty-tracking has a bug for constant-output override layers.** Sample bone (`lShldrBend`) at frame 31 returned base anim's value, not the override's `(zRot=75, yRot=30)`. Cause: blended output is constant across frames → dirty check sees "no change since last apply" → skips the write → DAZ's timeline animation re-overrides the bone underneath us. The override silently loses to base. This is also why **Mute/Solo toggling looked visually identical** during the user's earlier manual test.

### Decisive Implication: C++ port is now mandatory for the playback path

The playback architecture cannot ship in DazScript:
- Eval cost (0.66ms): great
- Apply cost is structurally broken in script — every per-frame `setValue()` pollutes the timeline. A 30-second user scrub would silently bake 15,000+ unwanted keys.
- The C++ SDK has `DzScene::setAutoKeyFrame(bool)` directly accessible, plus the option to bypass `beginEdit/finishEdit` per-bone overhead (~half the apply cost). C++ port realistically targets <16ms/frame for 60fps scrub.

**What this does NOT change**: Layer Edit Mode (swap-mode) remains pure-DazScript-viable. That pattern explicitly creates+deletes keys (it's *supposed* to write to the timeline), so auto-key is a non-issue. The two architectures are independent.

### Perf Data (Finn G8.1, 170 bones, 2 layers, 32 frames, DazScript)

| Metric | Value |
|--------|------:|
| Avg eval ms (math only) | **0.66ms** |
| Avg apply ms (DAZ writes + auto-key cascade) | **53.84ms** |
| Avg total per-frame | 54.5ms (~18fps) |
| Bones written/frame (after dirty filter) | 13 |
| Wall-clock for 32 frames | 6054ms |
| Timeline pollution | 574 extra keyframes |

### Gotchas / Learnings
- **DazScriptServer JS context is per-request for function declarations** — `function name() {}` declared inside `eval()` doesn't persist across MCP calls. But `Foo = bar` (no `var`) DOES persist as a global property. The POC's `ALP_Store` pattern works for data persistence; for functions, every MCP call has to re-eval the source.
- **Auto-key cleanup**: undo stack is *per-apply-call* (POC wraps each frame's apply in `beginUndo`/`acceptUndo`), so 32 Ctrl+Z would unwind a 32-frame test. Easier: reload the scene.
- **`setRawValue` is NOT a way to bypass auto-key in DazScript** — name is misleading. "Without firing the value-changed signal" doesn't mean "without creating a keyframe." Two different hooks.
- **MCP execution doesn't open dialogs** — but if a script calls `dlg.exec()`, the MCP request blocks until the dialog closes. Headless POC eval pattern (strip `dlg.exec()` via regex before eval) is the workaround when you need a script's setup but not its UI.

### Files Touched
- (None modified — perf test ran entirely via MCP, no source changes to POC)
- `MEMORY.md` — updated DazScripts ecosystem entry (separate from this work, during the Director split)

### Next Deliverable
**Begin C++ port of AnimLayerPro plugin** (Phase 1 of TODO). Reuse PoseLayerPro's build system, BoneGroups, JCM toggle. Target architecture proven in POC; just needs the C++ apply-step that controls auto-key state.

---

## Session: 2026-04-24 (morning — swap-mode validation)

### What We Did
- Built `AnimLayerPro_SwapProbe.dsa` — a focused test that snapshots the DAZ timeline, clears all keys, writes mock animation, then on second run clears and restores. Tests whether DazScript exposes the key-deletion APIs needed for "Layer Edit Mode" UX.
- Ran forward + reverse swap on Finn (G8.1 Male, 170 bones, 4310 keys covering rot + pos + scale).
- User visually confirmed: viewport animated correctly with the mock sway, DAZ's native dope sheet treats the injected keys as first-class draggable keys.

### Key Finding (unblocks architecture)
**`DzFloatProperty.deleteAllKeys()` works in pure DazScript.** No per-key loops, no SDK-only workaround. This was the make-or-break API for the swap-mode UX. Layer Edit Mode (Option A) is API-viable.

### What This Unlocks
Two independently validated architectures that compose cleanly:
- **Playback**: shadow-store → per-frame blend → one batch write per frame (POC main path — still needs perf validation)
- **Edit**: swap in the active layer's raw keys → user edits with DAZ's native dope sheet / timeline / curve editor → swap back on layer change

Biggest architectural win: we do NOT need to build a custom keyframe editor inside our pane. Users get DAZ's full native editing UI for free, just pointed at whichever layer they're currently authoring. Large scope reduction for the C++ port.

### Performance Data (Finn, 4310 keys, DazScript)
| Op | Time | Rate |
|----|-----:|------|
| Snapshot 4310 keys (read) | 631ms | ~6.8 keys/ms |
| Clear figure (10 channels × 170 bones = 1700 `deleteAllKeys()` calls) | 642-697ms | ~0.4ms/channel |
| Write 4310 keys (restore) | 923ms | ~4.7 keys/ms |
| **One-way swap** (clear + write) | ~1.5s | — |
| **Full round-trip** (snapshot + clear + write + verify) | ~2.2s | — |

Fidelity: **0 diffs** on round-trip across all 4310 keys. Bit-exact preservation.

~1.5s one-way is acceptable as "click layer → wait a beat → edit." C++ port likely cuts this 3-5×, putting one-way under 500ms.

### Patches Along the Way
- Initial `CHANNELS` covered only rot + translation (6). Expanded to 10 — added `xScale`/`yScale`/`zScale` + uniform `scale`. All snapshot/clear/restore loops iterate `CHANNELS` generically so no other code changed.
- Mock initially wrote to `xRot` which is NOT the visible bend axis on G8 shoulders (no motion observed). Rewrote to hit both `zRot` (45° primary bend) and `yRot` (20° secondary) so visible motion is guaranteed regardless of rig-specific axis mapping.

### Gotchas / Learnings
- DAZ's SDK-level X/Y/Z rotation axes don't map 1:1 to the UI's "Bend / Front-Back / Twist" labels — mapping depends on the bone's rotation order. For G8 `lShldrBend`, the visible "raise arm" axis is `zRot`, not `xRot`.
- DAZ's dope sheet doesn't always refresh immediately after a programmatic key rewrite — user may need to scrub one frame for the view to catch up. Underlying data is correct.

### Known Gaps (for later)
- Only validated on G8.1 Male. G9 untested — axis mappings may differ slightly.
- Morph/shape key animation not yet covered. Rare in anim clips but possible.
- Only tested on a 4310-key clip. Very long clips (30k+ keys) may show different perf curves.

### Files Created
- `AnimLayerPro_SwapProbe.dsa` — validation script for swap-mode API feasibility (will keep as regression test for future DAZ versions)

---

## Session: 2026-04-22 (continued)

### What We Did
- **Built AnimLayerPro_POC.dsa** — 550-line DazScript proof-of-concept with shadow keyframe store, f-curve evaluation, additive+override blend modes, dirty tracking, JCM suppression, DzTimer-based frame polling
- **Shadow store architecture validated** — all layer keyframes in JS memory, only ONE batch `setValue()` to DAZ per frame. Keyframe edits are pure memory ops (zero DAZ calls).
- **Fixed Unicode encoding** — DAZ's Qt 4.8 can't render `═` or `—` in labels. Replaced with ASCII dashes.
- **Fixed modal blocking** — first version used `dlg.show()` + `sleep`/`processEvents` loop which blocks all DAZ UI. Rewrote to action-menu pattern: `exec()` dialog does one action then closes, global `ALP_Store` persists across script runs, DzTimer runs in background for frame-change evaluation.
- **Tested in DAZ** — Hala (G8, 170 bones) detected correctly, Import Base captured 3630 keyframes, dialog renders properly.

### Decisions Made
- **Action-menu pattern over persistent dialog**: DazScript modal dialogs block all DAZ UI. Solution: dialog opens, user picks action, dialog closes, user works freely, re-run script to reopen. Timer runs in background.
- **DzTimer for frame polling**: `DzTimer.timeout()` signal fires through DAZ's event loop, enabling frame-change detection without blocking UI.
- **Global `ALP_Store` for persistence**: All state (layers, keys, perf data, timer ref) lives in global variable that survives across script runs.

### Gotchas / Learnings
- DazScript `dlg.show()` + `sleep()`/`processEvents()` loop = fully modal, blocks ALL DAZ interaction (viewport, menus, everything)
- DazScript can't render Unicode box-drawing characters (═) or em dashes (—) in Qt labels — shows as `â` garbage
- `DzTimer` signals DO fire even after the script's dialog is closed, as long as the timer object is referenced by a global var
- G8 Hala: 170 bones, 3630 keyframes imported from base animation

### Files Created
- `AnimLayerPro_POC.dsa` — proof-of-concept script (shadow store, f-curves, blend engine, action-menu UI)

### Files Modified
- (none pre-existing modified)

---

## Session: 2026-04-22

### What We Did
- **Created architect + reviewer agents** — `.claude/agents/` for AnimLayerPro. Architect is phase-aware (POC→C++→Timeline→Advanced), references the 883-line POC when porting, checks evaluation pipeline order and non-destructive guarantee. Reviewer's #1 check is the non-destructive guarantee ("disable all layers = original animation unchanged") and override/additive formula correctness.
- **Cross-project agent infrastructure** — Also created agents for Director (2), DazScriptServer (3), DazMCP (3). Total 10 agents across all DAZ projects.

### Files Created
- `.claude/agents/architect.md`
- `.claude/agents/reviewer.md`

---

## Session: 2026-04-20

### What We Did
- **Project inception** — created AnimLayerPro project folder and documentation
- **Design discussion** — mapped out what timeline-aware animation layers would look like for DAZ Studio
- **Gap analysis** — identified that PoseAnimLayerPro handles static pose blending but has no timeline awareness; this is the biggest gap in DAZ's animation toolset
- **Architecture exploration** — reviewed DAZ MCP animation primitives (keyframe CRUD, frame-change signals, batch property ops) and confirmed sufficient foundation for layer system
- **Animus cross-reference** — reviewed Animus project's planned NLA/layer architecture for design patterns (layer stack evaluation, override+additive modes, bone masks)

### Decisions Made
- **Separate project from PoseAnimLayerPro**: AnimLayerPro is a new plugin, not an extension of PoseAnimLayerPro. Different enough in scope (animation vs posing) to warrant its own project. Will share code/patterns from PoseAnimLayerPro.
- **C++ target**: Given PoseAnimLayerPro's working C++ infrastructure, going straight to C++ makes sense. DazScript prototype may still be useful for algorithm validation.
- **Approach TBD**: Need to decide whether to prototype in DazScript first or go straight to C++.

### Key Design Insights
- DAZ has no native animation layer system — this fills a major gap
- PoseAnimLayerPro's blend algorithm (`result[bone] += (layerPose[bone] - restPose[bone]) * layerWeight`) extends naturally to per-frame evaluation
- DAZ MCP exposes: `daz_set_keyframe`, `daz_get_keyframes`, `daz_remove_keyframe`, `daz_clear_animation`, `daz_set_frame`, `daz_get_animation_info` — all needed primitives exist
- Frame-change signal (`dzScene` SIGNAL `timeChanged(DzTime)`) is the hook for per-frame layer evaluation
- Animus planned the same feature set: override/additive modes, bone masks, animated weights, layer stack evaluation

### Files Created
- `CLAUDE.md` — project context
- `SESSION_START.md` — session resumption
- `SCRATCHPAD.md` — this file
- `TODO.md` — task tracking
- `INDEX.md` — file reference
