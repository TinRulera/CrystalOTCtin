# TinRulera – 64px HD sprites for CrystalOTCtin

## Compatibility baseline

This branch is based on the existing Redemption/CrystalOTCtin client and deliberately leaves `data/setup.otml` at `sprite-size: 32`. **Do not change it to 64 to enable HD graphics**: it represents the logical tile size used throughout drawing and protobuf sprite placement, not simply the resolution of the original artwork.

- `src/client/spritemanager.cpp` uses `SpriteAppearances` for Tibia 12.81+ when protobuf sprite loading is enabled; the existing CWM loader is for the traditional SPR pathway and does not automatically override protobuf sheets.
- `src/client/spriteappearances.cpp` reads the original LZMA-compressed 384×384 sprite sheets, with per-sheet sprite layouts from 32×32 to 384×384.
- `src/client/thingtype.cpp` assembles textures from sprite IDs, creates animation frames and handles creature recoloring masks. These IDs and frame relationships must be preserved.

## Target

The intended HD mode **refines the same artwork** at 2× source resolution (32→64 pixels per base tile), with no reinterpretation of Tibia item IDs, collisions, creatures, effects or animations. xBRZ is a candidate scaling method; actual xBRZ support must be integrated/tested, not simulated by changing the logical tile size. Preserve alpha edges to prevent halos.

## Required implementation phases

1. **Texture-space decoupling**: keep the world tile size at 32; make generated texture atlas pixels twice as dense, scaling all source images and texture rectangles consistently. Keep game-coordinate rects, offsets, lights and movement at their original size.
2. **Appearance-safe source processing**: scale each extracted sprite (including large/mixed-layout sheets) and all relevant creature color masks consistently. Keep original IDs and frame ordering.
3. **Per-mode cache separation**: avoid mixing 32px and 64px cached textures. Switching modes must invalidate/rebuild all relevant texture data safely, or require client restart.
4. **xBRZ integration**: add a genuine xBRZ 2× implementation or a reproducible offline converter with its license and source. Do not claim that nearest-neighbor or bilinear is xBRZ.
5. **Resource validation**: verify mixed-layout 64/96/128/192/384 source sprites, translucency, animated effects, missiles, creatures with recoloring masks, floor items, UI previews and texture memory (64px textures cost ~4×).
6. **CI and runtime tests**: build on Windows, launch against the 15.x protobuf catalog and compare screenshot/frame output in both modes.

## Current status

The branch has been isolated for this work and this document records the verified source paths. **HD engine implementation, conversion and runtime testing are not yet completed.** The default branch remains untouched.


## Native xBRZ 2x build

Download upstream xBRZ 1.8 from https://sourceforge.net/projects/xbrz/files/xBRZ/ .
Extract the source directory containing xbrz.cpp, xbrz.h and its companion headers.
Configure the existing client build with:

    cmake -S . -B build -DOTCLIENT_XBRZ_SOURCE_DIR=/absolute/path/to/xbrz

Keep your usual toolchain and platform options. CMake reports the selected backend.
Without this option the build uses Scale2x, not xBRZ. Upstream xBRZ is GPL-licensed;
review its license and any applicable exceptions before distributing a linked client.
The upstream source is not bundled or downloaded automatically.

In Graphics Options select Sprite Quality > HD (64px), then restart the client.
The selection is saved immediately, independently of Apply/Cancel.
Classic remains the default. GPU-size limits can cause individual frames to fall back
to classic resolution. Build and visual verification remain required.
