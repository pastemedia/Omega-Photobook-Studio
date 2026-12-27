# Omega Photobook Studio · 0.1 engineering preview

Offline Qt 6 desktop editor for photo albums. This build makes RGB customer proofs. **Do not send its output directly to press.** No press certification, CMYK conversion, binding compensation or printer calibration is included.

## Make a first book

1. Start the editor with a 210 mm square four-page book, or use File → New for custom dimensions. The first and last sheets are individual covers. The middle sheet spans two facing pages.
2. Import JPEG or PNG photographs. TIFF depends on the Qt image format plugin. Select a sheet and drag a photograph onto the canvas. Dropping onto an existing frame replaces the photo. Double-click a thumbnail to use it in the selected frame. Click empty canvas to clear the selection.
3. Add up to four photographs manually per spread. Select a frame for Crop / caption. Horizontal and vertical position range from 0 to 1 over the available crop travel. Edit → Pin protects a frame from reflow. Album → Lock protects the whole sheet.
4. Add spreads before Auto design to distribute photographs across more pages. The draft uses library order and scores layout alternatives by visible image area. It leaves covers, locked sheets and pinned or captioned spreads intact. Unlocked interiors are rebuilt, including removal of repeated placements. Undo is available.
5. For class albums import strictly matched photos first. Choose Album → Review school roster. Supply UTF-8 CSV or XLSX sheet1 with columns `id,name,photo,class` in order. Use text IDs, full filenames and values without formulas. Review every match. Confirming appends locked 12-person spreads in roster order. Remove unused blank spreads before export.
6. Save as .ophoto. Embedded originals are private. Share the PDF instead of the editable archive. Check names, crops, font coverage, title fit and the centre fold visually. The dashed 5 mm guides are screen-only.
7. Preflight warns below 250 ppi. The optional 300 ppi RGB JPEG export blocks empty sheets and low resolution, then stages separate covers and interior spreads plus a hash manifest in a new directory.

## Build and test

Use C++20, CMake 3.22+, Qt 6 Widgets and libzip with its CMake configuration. On Debian 13 install qt6-base-dev, qt6-image-formats-plugins, libzip-dev, ninja-build and qpdf. On Windows use Visual Studio 2022 x64, Qt 6.8.3 MSVC, vcpkg libzip:x64-windows and the vcpkg toolchain as shown in the workflow.

```sh
cmake -S . -B build -G Ninja
cmake --build build
ctest --test-dir build --output-on-failure
qpdf --check build/sample.pdf
build/OmegaPhotobookStudio
```

CTest creates synthetic fixtures in the build directory. The CLI uses Qt GUI services. Set QT_QPA_PLATFORM=offscreen on headless hosts. Use a JSON proof profile containing only `{"minPpi":250}`. Exit codes are 0 for success, 1 for error, 2 for preflight warnings.

```sh
omega-photobook-cli validate album.ophoto
omega-photobook-cli preflight album.ophoto --profile profile.json --report report.json
omega-photobook-cli export album.ophoto --preset proof --output proof.pdf
omega-photobook-cli export album.ophoto --preset lab-spreads --output delivery
```

## Constraints and remaining work

- v1 ZIP schema stores a JSON manifest and SHA-256 keyed original bytes. The working set is memory resident. Stay below 1 GiB total archive payload, 128 MiB per image and 62 MP per decoded photo. Keep backups. Use trusted inputs. Save before imports. A single local recovery snapshot is attempted every minute when dirty. Run one editor instance at a time.
- Drafting uses ten geometric treatments. Event detection, culling, ratings, themes, free transforms, face-aware crops, linked files, a durable edit journal, a disk catalog and bounded background workers remain pending. Larger libraries and high-resolution exports can block the UI. Qt uses installed fonts and local image plugins.
- This is a proof workflow. Add measured lab profiles, approval invalidation, bleed, cover/spine geometry, colour management and independent validation before any production pilot. Validate on Windows and low-memory hardware. Complete distribution notices, dependency audit, SBOM, signed installer and operator acceptance before release.

## Source and license

GPL-3.0-or-later. See LICENSE. The sdk folder contains the unmodified foundation UUID and geometry sources and headers from [Omega Graphics Studio](https://github.com/pastemedia/Omega-Graphics-Studio-/tree/69828cfac933ccaa9cd1ce05b35ab9e77104aa32/core/foundation), GPL-3.0-or-later. This subset supplies identifiers and physical unit conversion. Qt currently supplies drawing and PDF generation. Full Graphics Studio document and rendering integration remains to be validated. External dependencies include Qt 6 and libzip under their respective licenses.
