# AnimLayerPro - Project Context

> **Ecosystem**: This project is part of the [DazScripts workspace](../CLAUDE.md).
> When making significant changes (new features, status changes, architecture shifts, new shared patterns),
> update `../CLAUDE.md` — specifically the AnimLayerPro section and any affected cross-project relationships.

## What This Plugin Does

AnimLayerPro is a DAZ Studio plugin that adds timeline-aware animation layers — the biggest missing feature in DAZ's animation toolset. Think Maya Animation Layers or Blender's NLA Editor, but native to DAZ Studio.

Users can create animation layers with independent keyframe tracks, blend them with override/additive modes, mask layers to body regions, and animate layer weights over time. Non-destructive: disable all layers and you're back to the base animation.

## Core Philosophy

- **Non-destructive**: Layers blend on top of base animation. Disable = revert.
- **Body-part thinking**: Users pick "Left Arm" or "Torso", not individual bones.
- **Performance-first**: JCM disable during scrub/drag, re-enable on release.
- **G8 + G9 support**: Auto-detect figure generation, correct bone names for both.
- **Timeline-native**: Layers are per-frame, not static poses — animation, not just posing.

## Relationship to PoseLayerPro

AnimLayerPro extends the concepts proven in PoseLayerPro:
- PoseLayerPro = **static pose** layering (single point in time)
- AnimLayerPro = **animation** layering (keyframe tracks across timeline)

Shared infrastructure from PoseLayerPro: blend algorithm, bone groups, JCM toggling, G8/G9 detection, DzPane UI patterns.

## Quick File Lookup

**See [INDEX.md](INDEX.md) for complete file reference**

## Tech Stack

- **Language**: C++ (DAZ Studio 4.5+ SDK, Qt 4.8.1)
- **Build**: CMake + Visual Studio 2022
- **UI**: DzPane (dockable pane inside DAZ Studio)
- **Prototyping**: DazScript (.dsa) for proof-of-concept
- **Reference**: PoseLayerPro at `../PoseLayerPro/`

## Architecture

> **Status as of 2026-04-30**: Phase 1B complete (blend engine, layer stack, full pane UI, edit mode, bake). Phase 1C complete (block timeline widget with NLE-style visualization). Plugin is functional: create layers, import base animation, enter edit mode, blend during scrub, visual timeline. Next: persistence (DUF saves) and user-reported fixes.

### Layer Stack
Each layer contains:
- Independent keyframe tracks (per-property f-curves)
- Blend mode: Override or Additive
- Weight (0-100%, animatable over time)
- Body part mask (9 regions from PoseLayerPro)
- Solo/Mute toggles

### Evaluation Pipeline
```
On frame change:
  for each visible layer (bottom to top):
    evaluate layer keyframes at current frame
    apply blend mode (override replaces, additive stacks)
    apply body part mask
    apply weight (possibly animated)
  write final blended values to scene
```

### Key Differences from PoseLayerPro
| Feature | PoseLayerPro | AnimLayerPro |
|---------|-------------|----------|
| Data per layer | Single PoseSnapshot | Keyframe tracks (f-curves) |
| Timeline aware | No | Yes — evaluates per frame |
| Weight animation | Static slider | Animatable curve |
| Blend modes | Additive only | Override + Additive |
| Use case | Pose blending | Full animation layering |

## Development Guidelines

### Code Style
- Follow PoseLayerPro patterns (same SDK, same Qt version)
- Bone value access: `bone->getXRotControl()->getValue()`
- Bone modification: `p->setValue((float)snap.xRot)` (single-arg for current time)
- Keyframe: `p->setValue(time, (float)value)` (two-arg for specific time)

### DAZ Animation Primitives
- Per-property keyframe tracks are independent
- Frame-change signal: `dzScene` SIGNAL `timeChanged(DzTime)`
- Batch property operations via `DzPropertyGroup` iteration
- JCM toggle via `DzERCLink::setActive(bool)` on cached links

## Shadow Store Architecture (proven in POC)

All layer data lives in JS/C++ memory — DAZ is only touched for one batch write per frame:
- **Layer editing** (add/move/delete keys, weights, masks) = pure memory, zero DAZ calls
- **Scrub/playback** = evaluate f-curves in memory, blend, ONE `setValue()` per bone
- **Dirty tracking** = skip bones whose blended result hasn't changed
- **JCM suppression** = disable during scrub, re-enable on stop
- **Bake to DAZ** = only slow operation (intentional, progress bar)

### C++ SDK Gotchas (discovered during port)
- `DzTime` is `typedef int` in C++ — no `.valueOf()`. Use `(double)` casts for frame calculation.
- `DzTimeRange` has `getStart()`/`getEnd()` methods, not public members.
- `setValueNoKey()` pattern: disable `canAnimate()` before `setValue()` to prevent auto-key. Re-enable after.
- Destructor must disconnect scene signals before cleanup — skeleton may already be destroyed during app shutdown.

### DazScript Gotchas (discovered in POC)
- `dlg.show()` + `sleep()`/`processEvents()` = fully modal, blocks ALL DAZ UI
- Solution: action-menu pattern — `exec()`, do one thing, close. Global state persists.
- `DzTimer` signals fire even after dialog closes (if timer obj is in global var)
- Qt 4.8 labels cannot render Unicode box-drawing or em-dash chars — use ASCII only
- `DzTime` constructor in script: `DzTime(frameNumber * Scene.getTimeStep().valueOf())`

## Using SCRATCHPAD.md
Add session entries at top. Archive when >300 lines.

## Build & Deploy
```bash
# Configure
cmake -B build -S . -G "Visual Studio 17 2022" -A x64 \
  -DDAZ_SDK_DIR="C:/Users/Public/Documents/My DAZ 3D Library/DAZStudio4.5+ SDK"

# Build
cmake --build build --config Release

# Deploy (admin PowerShell)
Copy-Item build\lib\Release\AnimLayerPro.dll "C:\Program Files\DAZ 3D\DAZStudio4\plugins\"
```
