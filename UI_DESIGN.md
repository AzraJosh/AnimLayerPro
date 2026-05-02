# AnimLayerPro — UI Design

> Resolved design for the C++ plugin's pane UI. Source of truth for the AnimLayerPane implementation.
> Decisions made 2026-04-24 after POC validation phase.

---

## Goals

1. **Familiar mental model** — Photoshop-style layer stack, but for animation tracks instead of pixels.
2. **DAZ-native editing** — users edit individual layer keyframes using DAZ's own dope sheet, timeline, and curve editor — not a custom widget. Achieved via Layer Edit Mode (the swap-timeline-contents pattern validated in `AnimLayerPro_SwapProbe.dsa`).
3. **Scannable at scale** — typical animation work has 10-30 layers. The pane must stay readable and uncluttered with that many rows.
4. **No mode confusion** — at any moment, the user knows whether they're seeing the blended composite or editing one specific layer's raw keys.

---

## Core Philosophy

- **Non-destructive** — base animation stays intact. Disable all layers = revert.
- **One layer being edited at a time** — Layer Edit Mode is exclusive. Either the timeline shows the blend (default) or it shows one specific layer's keys (edit mode).
- **No "active layer" concept** — simplification from PoseLayerPro. The Edit button on each row is the only way to focus a specific layer.
- **DAZ does the keying** — no custom Capture/Record button. While in edit mode, the user uses DAZ's native key-creation tools (Set Key, dope sheet, etc.) since the timeline is showing that layer's keys.

---

## Pane Layout

```
┌─ AnimLayerPro ────────────────────────────────────┐
│ Figure: Finn (G8.1) — 170 bones        ⚙ Settings │
├───────────────────────────────────────────────────┤
│ ⚠ EDITING "Head Turn" — timeline showing layer    │ ← edit-mode banner
│   keys. Use DAZ's timeline / dope sheet to edit.  │   (only visible while
│   [Exit Edit Mode]                                │    editing)
├───────────────────────────────────────────────────┤
│ Layers (top of stack = highest priority)          │
│ ┌───────────────────────────────────────────────┐ │
│ │ ⠿ [OVR ▾]  Head Turn          80% ━━━━━━━━ ─ │ │
│ │   [Mute] [Solo] [✏ Edit]   Mask: Head ▾       │ │
│ │   12 keys, frames 0-30                         │ │
│ ├───────────────────────────────────────────────┤ │
│ │ ⠿ [ADD ▾]  Breathing          50% ━━━━━─── ─ │ │
│ │   [Mute] [Solo] [✏ Edit]   Mask: Torso ▾      │ │
│ │   60 keys, frames 0-120                        │ │
│ ├───────────────────────────────────────────────┤ │
│ │ ⠿ 🔒 Base Animation          100% ━━━━━━━━━ ─ │ │
│ │   [Mute] [Solo] [✏ Edit*]  Mask: All ▾        │ │
│ │   2270 keys, frames 0-31                       │ │
│ └───────────────────────────────────────────────┘ │
│                                                    │
│ [+ Override]  [+ Additive]    [▼ Bake]  [Save]    │
└───────────────────────────────────────────────────┘
```

Implementation: `QScrollArea` containing a vertical `QVBoxLayout` of dynamically-built row widgets (NOT pre-allocated like PLP's 8-row pattern — animation work needs more layers).

---

## Per-Layer Row

| Element | Purpose | Notes |
|---------|---------|-------|
| Drag handle (`⠿`) | Reorder layers | Drag-drop within the stack. Top = highest priority. |
| Mode badge (`OVR ▾` / `ADD ▾`) | Per-layer blend mode | Click to toggle. Override replaces; Additive stacks. |
| Name (editable) | Layer identifier | Double-click to rename. |
| Weight slider | Layer contribution % | 0-100% integer. Animatable curve later (Phase 2). |
| `Mute` button | Skip this layer in blend | State persists per layer. |
| `Solo` button | Hide all other layers | Mutually exclusive across stack. |
| `Edit` button (`✏`) | Enter Layer Edit Mode | The headline interaction. Disabled when layer is locked. |
| Mask popup (`Mask: X ▾`) | Body-part mask | Director-style popup (All/None/Solo/Presets). NOT 9 inline checkboxes — saves vertical space at scale. |
| Key-count summary | Orientation | "12 keys, frames 0-30" — read-only, helps users scan the stack. |
| Lock icon (`🔒`) | Guard against accidental edit | Small icon next to name, click to toggle. Hidden by default for non-base layers (added on demand). When locked, Edit is disabled; everything else still works. |

**No top-level Lock button** — keeps the row visually clean per the user's "just Mute/Solo/Edit" rule. Lock is a subtle per-name affordance.

---

## Layer Edit Mode (the headline UX)

The mechanism proven in [AnimLayerPro_SwapProbe.dsa](AnimLayerPro_SwapProbe.dsa).

### Entering edit mode (click `Edit` on a layer row)
1. Snapshot current blended output (so we can restore the visual state on exit).
2. Clear all keys from DAZ's timeline for the figure (`deleteAllKeys` on every channel).
3. Write the active layer's shadow-store keys to the timeline as native DAZ keys.
4. Show the edit-mode banner at top of the pane.
5. Dim all other layer rows in the stack (~40% opacity, interactions disabled).

### While in edit mode
- The user works directly in **DAZ's timeline, dope sheet, and curve editor** — fully native.
- Any key add/move/delete operates on what's now in the timeline (which is this layer's keys).
- Other DAZ tools (pose presets, manual bone manipulation, set-key shortcuts) all work normally.
- The plugin doesn't need any custom keyframe-editing widgets.

### Exiting edit mode (click `Exit Edit Mode` banner button)
1. Read the current timeline state back into the active layer's shadow store (`captureFromTimeline`).
2. Clear the timeline.
3. Re-write the blended composite (so the timeline display matches what the user sees during normal playback, OR leave timeline empty if the runtime apply path is overriding pose values directly — see implementation note below).
4. Hide the banner, restore opacity on dimmed rows.

**Implementation note**: The runtime apply path in C++ writes blended pose values via `setRawValue` (or equivalent), wrapped in `DzScene::setAutoKeyFrame(false)` so no keys are created. So the timeline can stay empty during normal playback (the apply happens via direct property override per frame). The bake-to-timeline operation is the only time keys get committed.

### Edit mode + figure switch
If the user changes the primary selection while in edit mode on Figure A:
- **Auto-exit edit mode** (read Figure A's timeline back into its shadow store, restore Figure A's blended display).
- Then swap pane to show Figure B's stack.
- No warning dialog — silent and preserved.

---

## Auto-Created Base Layer

When the user first selects a figure that has timeline animation:
- Plugin auto-imports the figure's timeline keys into a new layer named `Base Animation`.
- Default mode: **Additive** (the user's choice — matches the spirit of "the base animation is the floor everything else stacks on").
- Default weight: 100%.
- Default state: **locked** (lock icon shown next to name).
- Locked = Edit button disabled. Mute/Solo/Weight all still work (so user can still dim base or focus overrides).

**To edit the base anim**: user toggles the lock icon → Edit button becomes available → click Edit → standard Layer Edit Mode flow.

If the figure has no timeline animation, no base layer is auto-created — user starts with an empty stack and adds layers manually.

---

## Multi-Figure Handling

**Auto-switch on selection.** Plugin listens to `dzScene` SIGNAL `primarySelectionChanged(DzNode*)`. On figure change, swap the displayed stack to the new figure's stack.

Per-figure storage adopts Director's `m_figureStore` map pattern:
- `QMap<QString, FigureData>` keyed on figure node name.
- `FigureData` contains the layer stack for that figure, plus any per-figure UI state.

If the user is in Edit Mode on Figure A when they click Figure B: auto-exit edit mode (see Edit Mode section), then switch.

---

## Persistence

**Primary: DUF-embedded** (Director's pattern). Use `DzSimpleSceneData("AnimLayerProData", true)` registered at construction + after every scene load. Serialize layer stacks for all figures into JSON, embed in DAZ's scene-data system.

**Secondary: Sidecar JSON** as backup only. `<scenefile>.alp.json` written alongside saves. The sidecar is for disaster recovery — DUF is the source of truth.

**Save-on-mutate pattern** (also from Director): every layer state change (add, delete, reorder, weight change, mute/solo toggle, mask change, key edit on exit-from-edit-mode) calls `saveToSceneData()`. So when DAZ writes the DUF, the data is always current.

---

## Visual States

| State | Appearance |
|-------|------------|
| Normal layer | Full opacity, all controls interactive |
| Muted layer | Name + weight slider greyed (~50%); Mute button shows pressed state |
| Soloed layer | Solo button shows pressed state; all other layers visually muted |
| Locked layer | 🔒 icon visible next to name; Edit button disabled |
| In edit mode (this row) | Edit button shows pressed state; banner shows this layer's name |
| In edit mode (other rows) | ~40% opacity, all controls disabled |
| Drag-active | Row floats with ~80% opacity, drop zones highlight |

---

## Stack-Level Controls (bottom of pane)

| Button | Action |
|--------|--------|
| `+ Override` | Add new layer at top of stack, mode=Override, weight=100%, empty curves |
| `+ Additive` | Add new layer at top of stack, mode=Additive, weight=100%, empty curves (defaults match user's preference) |
| `▼ Bake` | Bake current blended composite to DAZ timeline as keyframes. Confirmation dialog with frame range selector. |
| `Save` | Save current stack to JSON file (`QFileDialog`). Uses sidecar format. |
| `Load` | Load stack from JSON file. Confirmation if current stack will be replaced. |

---

## Defaults

| Setting | Default |
|---------|---------|
| New layer mode | Additive |
| New layer weight | 100% |
| New layer mask | All body parts enabled |
| Auto-create base | Yes, if timeline has keys |
| Base layer locked | Yes |
| Base layer mode | Additive, 100% weight |
| Edit-mode dimming opacity | ~40% (non-edited rows) |
| Bake range | Scene play range (start to end) |

---

## Deferred (out of v1)

- **Per-row mini-timeline strip** (key positions visualized inline) — useful but doubles row height; add only if users request.
- **Animatable layer weights** — weight curves over time (Phase 2 in TODO).
- **Layer groups / folders** — Phase 3.
- **Onion skinning per layer** — Phase 3.
- **Morph keys** — Phase 3 (currently rotation + translation + scale only).
- **Drag layers between figures** — out of scope; copy/paste between figures planned for Phase 3.
- **AI-assisted inbetweening** — long-term backlog idea (separate research thread).

---

## Open Questions for Later

- Should the `Bake` button bake the *visible* composite (respecting mute/solo) or *all* layers? (Recommend visible — matches what the user sees.)
- Should locked layers be visually distinct from unlocked beyond the icon? (e.g., slight background tint for the row.) Decide during first build pass.
- Edit Mode banner placement — top of pane vs. floating overlay? (Top of pane is simpler; if it gets cramped at small pane widths, revisit.)
