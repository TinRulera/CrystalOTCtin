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

Native xBRZ 1.8 is enabled by default. CMake FetchContent downloads the official
archive from SourceForge and verifies its pinned SHA-256 before building it.
Use the normal client build instructions; no extra parameters are required.
The first configure needs network access. For offline builds, provide
-DOTCLIENT_XBRZ_SOURCE_DIR=/absolute/path/to/xbrz (containing xbrz.cpp and headers).
To explicitly use the Scale2x fallback, configure with -DOTCLIENT_ENABLE_XBRZ=OFF.

Upstream xBRZ is GPLv3-licensed. Review its license and any applicable exceptions
before distributing a linked client; automatic fetching does not waive those terms.

In Graphics Options select Sprite Quality > HD (64px), then restart the client.
The selection is saved immediately, independently of Apply/Cancel.
Classic remains the default. GPU-size limits can cause individual frames to fall
back to classic resolution. Build and visual verification remain required.


## Remastered appearance packs

HD mode accepts optional RGBA PNG replacement frames at:

    /data/hd-sprites/<client-version>/<numeric-category>/<appearance-id>/<animation-phase>/<frame-index>.png

Phase and frame indices are zero-based. The PNG must be exactly twice the
original full frame width and height (including transparent padding). Keep the
original alpha bounds, anchor and animation timing: the logical crop metadata
is still derived from the original sprite. Appearance IDs are client IDs, not
server item IDs. Recolorable outfits are deliberately excluded until a matching
HD mask format is implemented. Missing or invalid-sized replacements use the
automatic scaler. Classic mode ignores replacement packs.

Automatic processing uses xBRZ 2x followed by bounded local luminance
enhancement on opaque pixels, excluding outfit mask layers. This is not
hand-redrawn artwork. No replacement artwork is bundled.


## Runtime configuration and validation

Select HD 256 and HD sharpness in Graphics, apply and restart.
Sharpness 0 disables the CPU contrast pass; 100 is the default.
Map - HD Sharpness is a separate optional post-processing shader.
The GLSL shader is intended for GL-based backends (including ANGLE);
native Vulkan support is not established.

On otc-256-HD-work, native textures are available while two background
workers build 8x textures (4x on larger sheets). Generated textures stay
in memory until unloaded. Old /hd-cache files are ignored and left intact.
Restart after installing a new hd-sprites directory. The map uses a 2x or
4x framebuffer depending on viewport and zoom, subject to GPU limits.
Small UI slots use 2x when supported. Sharpness 0 skips CPU sharpening.

Validation checklist: compare the same map at identical zoom in classic
and HD, verify startup and atlas logs, outfit recoloring, animated items,
inventory icons, map transitions and GPU memory. Test the optional shader
separately. No hand-redrawn artwork is supplied by this implementation.

HD rendering uses the full logical frame to retain interpolated silhouette edges. Original crop metadata remains available for logical sizing and light anchors. Replacement artwork must preserve the frame dimensions and logical anchor; it need not reproduce the original alpha crop exactly.


## Preparing replacement artwork

The editor-only ThingType::exportImage supports modern Protobuf appearance sheets.
Exported sheets contain multiple patterns, layers and animation phases; isolate
one complete logical frame before using the preparation utility.

Install Pillow and run:
```sh
python tools/prepare_hd_frame.py original.png data/hd-sprites 1530 0 1234 0 0
python tools/validate_hd_pack.py data/hd-sprites
```

The identifiers above are illustrative, not verified appearance IDs.
The preparation utility produces nearest-neighbor templates for artists,
not finished HD art. The validator checks PNG headers and directory layout,
not the exact appearance metadata or complete PNG decoding.
