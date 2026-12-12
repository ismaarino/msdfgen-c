# msdfgen-c

A C99 API wrapper around [Chlumsky/msdfgen](https://github.com/Chlumsky/msdfgen). It generates signed distance fields from manually
constructed shapes or font glyphs. This project does not provide a CLI, just the C API.

<p align="center">
  <img src="radical212.png" alt="Radical 212 龍 'dragon' with msdfgen-c" width="300" height="300">
  <br>
  <sub>Radical 212 龍 'dragon' with msdfgen-c.</sub>
</p>

## Building

Requirements: CMake 3.15+, a C99 compiler, a C++11 compiler, and Git.
CMake fetches and builds msdfgen v1.13.1 and FreeType 2.13.3 from their
upstream Git repositories. No preinstalled FreeType is required.
Linux and Windows are supported; CI is configured to build and test both static
and shared libraries on each platform.

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
cmake --install build --prefix /path/to/install
```

Set `BUILD_SHARED_LIBS=ON` for shared libraries. For offline builds, provide
`-DFETCHCONTENT_SOURCE_DIR_MSDFGEN=/path/to/msdfgen` and
`-DFETCHCONTENT_SOURCE_DIR_FREETYPE=/path/to/freetype` with source checkouts
matching the pinned versions. Updating either dependency requires changing its
tag and testing the wrapper. FreeType's optional external zlib, bzip2, PNG,
HarfBuzz and Brotli dependencies are disabled; formats relying on those
optional features may not be supported. msdfgen's SVG, PNG, Skia and
standalone executable are disabled.
Tests automatically use the bundled ABeeZee Regular font to check glyph metrics
and distance-field output. Its copyright notice and SIL Open Font License 1.1
are included in `tests/fixtures/abeezee/OFL.txt`; the font is used unmodified
and is not installed with the library.

An installed CMake consumer can use `find_package(msdfgen-c CONFIG REQUIRED)` and
link `msdfgen-c::msdfgen-c`. Static consumers also need a C++ runtime; using
CMake with C++ enabled allows CMake to select the appropriate linker.
The installation includes the upstream libraries and FreeType. For shared
builds, their shared libraries must also be available at runtime (for example,
on `PATH` on Windows).

## Usage

```c
#include <msdfgen-c.h>

int make_glyph(const char *path, float pixels[32*32*3]) {
    msdfgen_c_font *font = NULL;
    msdfgen_c_shape *shape = NULL;
    msdfgen_c_transform t = { 32, 32, 0.125, 0.125, 0.125 };
    msdfgen_c_status result;

    result = msdfgen_c_font_open(path, &font);
    if (result == MSDFGEN_C_OK)
        result = msdfgen_c_shape_create(&shape);
    if (result == MSDFGEN_C_OK)
        result = msdfgen_c_font_load_glyph(font, 'A', shape, NULL);
    if (result == MSDFGEN_C_OK)
        result = msdfgen_c_shape_normalize(shape);
    if (result == MSDFGEN_C_OK)
        result = msdfgen_c_shape_color_edges(shape, 3.0, 0);
    if (result == MSDFGEN_C_OK)
        result = msdfgen_c_generate(shape, MSDFGEN_C_MSDF, 32, 32, &t, pixels, 32*32*3);
    msdfgen_c_shape_destroy(shape);
    msdfgen_c_font_destroy(font);
    return result == MSDFGEN_C_OK;
}
```

Shapes and fonts are owned by the caller and destroyed using their corresponding
destroy functions, which accept NULL. A font owns its FreeType context. Loading
a glyph replaces the shape only on success. Glyph coordinates and advances
are in em units; whitespace glyphs can have no outline and cannot be generated.
Manual contours must be closed, with matching adjacent endpoints.

Normalize shapes and color edges before generating MSDF or MTSDF. The transform
uses `pixel = scale * (shape_coordinate + translate)` and `range` is the full
distance range in shape units. Buffers contain tightly packed, interleaved
floats, with 1, 1, 3 or 4 channels for SDF, PSDF, MSDF or MTSDF respectively.
`pixel_capacity` is the number of floats, not bytes. Rows run from bottom to top,
with X increasing left to right. Values are linear, not sRGB.

## Issues

If you find any bug please submit it to the issues section clearly stating the steps to reproduce the issue.
Do not request any feature that is not related to the C API or that doesn't exist in the original project.

## Licenses

The wrapper is licensed under the MIT License; see `LICENSE`. msdfgen,
FreeType, and the ABeeZee test font retain their own licenses; see
`THIRD_PARTY_NOTICES.md`. License notices for the installed libraries are
installed under `share/licenses/msdfgen-c`.
