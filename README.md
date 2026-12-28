# Omega Photobook Studio · 0.22 Release Edition

Offline Qt 6 desktop editor for wedding, travel, and portfolio photobooks. Includes PDF customer proofs, HTML5 client proofing flipbooks, non-destructive photo tone & RAW/DNG support, print lab presets, ICC CMYK soft-proofing, PDF/X-4 output intent with vector text (K-only black) & spot foil/UV plates, and offline face-aware cropping. Verify press output with your print operator.

## Install on Windows x64

Download **`Omega-Photobook-Studio-0.22.0-x64-Setup.exe`** (or the portable ZIP) from [GitHub Releases](https://github.com/pastemedia/Omega-Photobook-Studio/releases/latest) and verify its SHA-256 against the adjacent `.sha256` file using PowerShell `Get-FileHash .\Omega-Photobook-Studio-0.22.0-x64-Setup.exe`. The installer is unsigned, installs per user with a modern setup wizard (license, install info, optional desktop shortcut, and `.ophoto`/`.otemplate` file associations), and supports automatic update checks from **Help → Check for updates…**. Use Windows Settings to uninstall. Store albums outside the installation directory.

**Author:** POD Manipur (`podmanipur@gmail.com`)  •  **Publisher:** Omega Offset Printers  •  **License:** GPL-3.0-or-later

**Project compatibility** — Version 0.22 opens project versions 1–9. Albums with non-destructive tone adjustments, spot foil/UV finishes, or client review notes use schema 9. Custom backgrounds, textures, frames, borders, or clipart use schema 8; shaped frames use schema 7. Other projects save as schema 6. Use Save As to keep an original for older versions.

## Wedding design assets

Open **Design → Assets** (Ctrl+Shift+W) for 44 built-in designs. Search across categories, save favourites on this computer and preview changes on the active sheet. Pick an accent from the album palette or choose a custom colour. Use **Cancel** to discard the preview or **Ctrl+Z** after applying a change.

- **Backgrounds, textures and borders** stack independently. Each applies to both pages of the current spread or to one cover. A custom border replaces the Indian collection edging. Remove it to restore the original. Check text contrast after changing the background.
- **Photo masks and frames** apply to selected photos or all photos on the sheet. The preview shows which option is active. Unlock, unpin and show all target frames first. Masks replace existing silhouettes. Use Undo to recover a previous mask. Custom grid cells keep their geometry and accept decorative frames only.
- **Clipart** inserts an independent layer at your chosen corner or page centre. Drag, resize, rotate, group, recolour or delete it using the standard canvas and layer controls. Repeated inserts start in the same position.
- Save the decorated album as a template to reuse its artwork without the original photos. Assets are drawn locally and require no downloads.

## Indian wedding library

Choose **Indian weddings** (Ctrl+Shift+T) or open the collection from Template Manager. Set the page size in the active album first. Use Studio 0.20 or later to open designs with the new themes.

1. Browse Jaipur Palace, Kerala Kasavu, Mehendi Garden, Marigold, Indigo Jali and Manipuri Weave. These designs draw inspiration from regional textiles, flowers and architectural details. Select a cover or event thumbnail for a larger preview.
2. Choose from 15 events. Pheras, Anand Karaj and Nikah are optional and start unchecked. Selecting a row previews it. Tick its box to include it. **Only selected** creates a short sequence with both covers and one event.
3. Change the names, date, typeface, frame style and gap (percentage of the shorter page edge). Edit individual event headings and try Signature, Portrait story or Mosaic. After creation you can edit text and frames on the canvas and save a reusable template. Check spelling and font coverage before export.
4. Start a new album to keep the active one intact. Optional event filling matches event tags in the current album, prioritises featured and highly rated photos and skips rejected images. The cover portrait and unmatched frames stay open. Double-click a photo to fill an available placeholder. Replace all illustrated placeholders before final export.
5. To redesign one sheet, select a matching cover or interior and review the confirmation preview. Replacement resets crops and replaces artwork. Photos carry over in frame order and unused originals stay in the library. Unlock or unpin the destination first. Undo with Ctrl+Z.

## Photo library and automatic culling

Import photos with Ctrl+I. Byte-identical originals share one library entry even under different names. The status bar reports skipped copies. Use the library filter and sort controls to find unused photos, favourites, top ratings, kept or rejected photos, and possible duplicates and blur. Search matches event names too. Sort changes display order without changing the stored import order.

Open **Review & auto cull** (Ctrl+Shift+B). Studio scans the album locally and proposes flags. Click a column to sort, select a row to inspect the photo and its closest group representative, or switch to a 2× centre view. Use Ctrl or Shift for batch selections. With the table focused, **P** keeps, **X** rejects, **U** clears the flag, **1–5** set stars and **0** clears a rating. Assign event edits the selected rows. The library also supports 0–5 shortcuts. Four and five stars earn the same layout priority as a favourite.

- **Similar** compares orientation-corrected previews by aspect ratio, luminance pattern, average colour and pixel differences. Each match points to a representative. Sharpness, protection, rating and resolution influence which shot leads. Different crops or heavy edits may be missed.
- **Soft** estimates edge strength on the preview. **Low detail** means insufficient evidence. Soft focus, smooth backgrounds, noise and motion can mislead the detector. If a similar group is entirely soft, the leading shot stays available for manual review. Check important faces on the original.
- **Protected** applies to placed photos, favourites, high ratings and previous Keep decisions. Existing explicit Keep and Reject flags take precedence. Restore original flags discards the proposed flag changes for this review.
- **Events** use recognised keywords in imported filenames and their immediate folders, including Mehendi, Haldi, Sangeet and Reception. When reviewing untagged photos, classic JPEG/TIFF EXIF DateTimeOriginal timestamps can group them by day and gaps over 90 minutes. Existing labels are preserved. Unknown photos without a usable time remain unlabelled. This is rule-based classification without visual scene recognition.
- **Apply review** commits decisions across the entire album, including filtered-out rows. Cancel leaves the album unchanged. Ctrl+Z undoes the review. Rejection never deletes an original or removes it from a spread. Auto design, unused-photo grids and automatic placeholder filling skip rejected photos. You can still place them explicitly. Save with 0.19 or newer to retain ratings, findings and decisions.

## Workspace and smart layouts

The left library filters by filename or event and can show unused, favourite or placed photos. On the right, **Pages** navigates and reorders spreads, **Layers** edits objects and **Layouts** suggests designs. Ctrl+K searches menu commands. F6 and F7 toggle the library and inspector, F8 hides or restores both, and F9 switches the workspace theme. Paper colours stay unchanged.

1. Select photos on a blank spread, or open an existing sheet with **Ctrl+R**. Choose **On this sheet**, **Add library selection** or **Replace with selection**. Replacement removes the old frames from that sheet. Originals stay in the library.
2. Select **Balanced**, **Least cropping** or **Feature favourites**. Compare up to five previews. Fit is the mean percentage of the originals that would be visible at default zoom. Balanced also scores relative frame size and starred images, so the highest-ranked preview can have a lower fit. Favourites are weighted when possible. Ranking uses dimensions and metadata locally. Review faces separately with the face-aware crop tool.
3. Click **Compare** for larger previews, choose a card, then **Apply layout**. Double-clicking a sidebar preview applies it directly. Existing captions, crop anchors and zoom stay with reused frames. Smart layouts straighten photos, replace masks with rectangles and leave text and shapes in place. Check independent overlays before exporting.
4. Leave **Reflow on add or remove** checked to enable automatic rearrangement on this sheet. Add photos by dropping into blank space or double-clicking a library photo with no frame selected. Adding, pasting, duplicating or deleting photos recomputes the top arrangement with the saved priority. Dropping on an existing photo replaces its contents and keeps the frame geometry. **Reflow on · Stop** freezes the current arrangement. Ctrl+Z reverses the entire edit including reflow.

Smart layouts support 1–12 photos on covers and 1–24 on interior spreads. The engine preserves frame order, reserves room for the sheet title, and compares row and column partitions with different left/right counts. Photos stay on their own side of the fold. For one panoramic photo across both pages use Ctrl+Shift+P. Locked, pinned, hidden, grouped or unfilled photo frames block smart arrangement. Selecting a manual grid or wedding layout switches off reflow, as does saving a reusable template. Open and save with 0.18 or newer to keep reflow settings. For whole-album planning use **Auto design** (Ctrl+Shift+D).

## Editable grids

Open **Design → Creative grids** (Ctrl+Shift+J) and choose a page and photo source. Use **Both pages** for a separate grid on each side or **Across the fold** for a single composition.

- **Honeycomb** packs regular hexagons into staggered rows. **Diamonds** uses interlocking tilted squares. Try each variation to change the direction of the pattern.
- **Hearts** creates one heart-shaped collage per area in variations 1 and 2. Variations 3 and 4 give every photo its own heart.
- **Custom** starts with a grid of four-sided frames. Choose the count and variation first. Drag orange dividers to resize adjacent frames and green corners to change their angles. Shared corners move together. A corner that meets the middle of another edge slides along it. Use the orange handle to move the row. Invalid drags keep the last valid shape.
- Adjust **Gap** or **Margin** without losing corner edits. **Undo** reverses a drag or reset. **Reset** restores the starting pattern. Changing the source, side, count or variation starts a new grid. Choose **Apply layout** to commit or **Cancel** to leave the album untouched.
- To continue editing, select **Rearrange placed photos** and the same page area, then **Custom**. The album or template stores the grid positions along with the photo masks. If you moved or rotated frames separately on the canvas, reapplying the saved grid returns them to its positions.

## Creative grids

Select photos in the library or use photos already placed on the sheet. Open **Design → Creative grids** (Ctrl+Shift+J) and choose **Circle slices**, **Polygonal**, **Asymmetric**, **Diagonal panels** or **Round tiles**. Try a different variation and adjust margin and gap in the live preview. Apply the layout and double-click a photo to refine its crop. Ctrl+Z undoes the layout.

Use 1–12 photos on one page or across the fold. **Both pages** arranges 2–24 photos as two separate grids. **Across the fold** creates one continuous composition and can place faces on the seam. Check the dashed guide before applying. Unlock and unpin affected frames first.

Shapes stay in place during photo swaps and can be reused in custom templates. Frame captions are clipped to the shape. Use a separate text layer for captions outside it.

## Full spreads and masonry

Open **Page layouts** with Ctrl+L. All layout changes can be reversed with Ctrl+Z.

- **Full spread** (Ctrl+Shift+P) fills both interior pages with one continuous photo, edge to edge at trim size. Choose a placed, selected or unused photo and check the live preview before replacing the existing frames. Other artwork remains in place. Double-click to adjust the crop. Keep important faces away from the centre fold.
- **Masonry grid** (Ctrl+Shift+M) stacks photos in columns with variable heights based on their aspect ratios. Choose automatic or 1–6 columns per page, and set margins and gaps in the album units. Use up to 12 photos on a cover or single page and 2–24 on both pages. The left page gets the extra photo for odd counts. No frame crosses the fold.
- Both layouts straighten photo frames. Existing captions and crop settings follow reused frames. Unlock and unpin affected photos first.

## Swap, crop and review

- **Swap photos** (Ctrl+Shift+X). Click the first frame, switch spreads or open album tabs, then click the second frame. The banner shows the source until you finish or cancel. On one spread you can also drag directly in swap mode or hold Alt+Shift while dragging. The photo, caption, zoom and relative crop position travel together. Frame position, rotation, opacity and grouping stay in place. Check framing after a swap between different aspect ratios. Hidden, locked and pinned frames are protected. Esc cancels.
- **Across albums.** Each album imports the incoming photo only if needed. Originals stay in their libraries. Save both tabs. Undo or redo from either tab updates both when their linked history entries are available. Undo later edits in the other tab first. Closing a tab, clearing redo or exceeding the 25-edit history can leave only the local history available.
- **Reorder spreads.** Drag thumbnails in Album Pages. The green line shows the insertion point. Hold near the top or bottom to scroll. Covers and locked spreads stay fixed and cannot be crossed. Esc cancels. You can also use Move earlier and Move later in the Album menu.
- **Slideshow.** Press F5 to play from the cover, or F11 and Play to start from the current sheet. Press P to pause or resume. Choose 2–30 seconds per sheet (5 by default), optionally loop, and turn page animations on or off. Controls hide after three seconds of playback inactivity. Move the mouse to show them. Esc exits.
- **Crop on canvas.** Double-click a photo or select it and press Ctrl+Shift+R. Drag inside the grid to reposition. Scroll to zoom around the pointer, or use the slider or + and − for centre zoom from 100% to 1000%. Reset or 0 restores a centred fill. Press Enter, click Apply or click outside the frame to commit one undo step. Esc or Cancel discards the draft. Crop / caption still offers numeric adjustments.
- **Full-screen preview.** Press F11 to open the current sheet. Use the left and right arrow keys, Page Up and Page Down, Space, the mouse wheel or click either side. Drag horizontally to turn a page. Home and End jump to the covers and the slider jumps directly to a spread. Clear Page flips for instant changes. Esc or F11 returns to the original editing position. This RGB preview uses scaled photos and a visual centre fold. Use the export tools for print checks.

## Photo placement and template management

- **Drag photos** from the library or File Explorer. Drop JPEG, PNG or TIFF files onto a frame to replace the photo and reset the crop and caption. A green highlight marks the target. A red outline protects pinned or locked frames. When dropping several photos on a frame, extras fill available placeholders on that sheet in frame order. Surplus photos stay in the library.
- **Drop on open canvas** to add up to 36 photos on that page. A single photo centres on the pointer, with its edges kept inside the page. Multiple photos form a compact grid. Existing artwork stays in position. Ctrl+Z undoes the placement and any new imports together.
- **Auto fill placeholders** (Ctrl+Shift+F) works on the current sheet or the entire album. Choose unused photos, unused favourites or a manual selection. Selection allows reuse of previously placed images. Library order keeps the original sequence. Best fit picks the closest available aspect ratio for each frame. Review the proposed sheets in Preview, then press Fill frames. Hidden, locked and pinned frames are skipped. Ctrl+Z reverses the full operation.
- **Template manager** lets you search names, type or reuse a category, star favourites, rename templates and move local copies to the recycle bin. Category and favourite settings stay on this computer in Templates/catalog.ini. Imported originals remain unchanged.

## Albums and reusable templates

- **Work in tabs.** Open one or more albums with Ctrl+O. Ctrl+N creates a new album. Ctrl+Tab and Ctrl+Shift+Tab cycle through tabs. Ctrl+W closes one. A dot marks unsaved changes. Each tab keeps its own undo history, sheet, selection, zoom, pan and photo filter. Opening the same file again selects its tab.
- **Save as template** writes an editable .otemplate for the entire album. The default Templates folder appears in the gallery. Use Import template to add a local copy of a design stored elsewhere. The template keeps text, titles, artwork, guides and folder names. Review personal wording before sharing. Original photos, photo names, crops and frame captions are removed. Sheets, folders and photo frames are unlocked for reuse.
- **Template manager** previews each sheet. Start a new album or replace a matching cover or spread of the same size. Replacement keeps photos in frame order, resets crops and leaves surplus photos in the library. Unlock and unpin existing artwork first. Undo with Ctrl+Z.
- **Fill placeholders.** Import photos, select a placeholder frame, then double-click a library photo. Check the remaining count in the library and run Preflight before exporting. Unfilled frames appear in output.

## Selection editing

- **Resize and rotate together.** Shift-click artwork or drag a marquee. Use a corner for proportional resizing, a side for one axis, Shift-drag a corner for free scaling, or turn the amber handle. Shift snaps turns to 15°. Esc cancels the preview. Each transform is one undo step. Unlock pinned or locked members first.
- **Selection properties (Ctrl+E).** Set width and height percentages and relative rotation. Check only the overrides you want to apply. Uniform opacity replaces gradients, and Object angle overrides each final angle. Color affects text and shapes. Font, text size, line weight and photo zoom affect matching types. Inline text overrides remain intact. Compare with Show original before applying.
- **Copy across albums.** Ctrl+C copies artwork and referenced photos. Choose a destination tab and sheet thumbnail and use Ctrl+V. New layers appear above existing ones. Paste shifts artwork into bounds, scaling it down if needed. On the source spread it offsets the copy by 5 mm when space permits. Ctrl+Shift+V preserves the original position or warns if a frame would fall outside the spread. Ctrl+D duplicates the selection. Whole folders retain nesting. Individual members copied separately become independent layers. Fixed template titles are excluded. The in-app clipboard survives closing the source tab. Identical photo bytes reuse the destination library entry. Undo removes the paste and newly imported assets together. During text editing, normal text clipboard shortcuts apply.

## Smart canvas

- **Select together.** Shift-click or Ctrl-click to toggle an unlocked object. Drag on empty space or a locked background to select intersecting objects. Shift-drag from blank space to extend. Ctrl+A selects editable artwork on this sheet. Esc cancels a drag or clears the selection. Ctrl-drag still draws a freeform guide.
- **Move together.** Drag any selected object. Arrow keys on the canvas nudge the selection 0.1 mm in metric mode or 0.01 inch in inch mode. Shift multiplies that by ten. Align, group or delete selected objects with Ctrl+Shift+A, Ctrl+Shift+G or Delete. Multi-object transforms keep existing folders and layer order intact.
- **Smart guides.** Temporary magenta lines identify nearby edges, centers, margins and equal gaps between two neighbors. Hide them independently of snapping. These overlays never appear in print or saved artwork.
- **Object snap.** Moving artwork snaps within six screen pixels of visible objects, trim, page and spread centers, and visible margins. Straight resize handles also snap on axis-aligned frames and freely resized groups. Constrained corners and rotated individual resize handles retain their own geometry. Hold Alt during movement to bypass snapping. Grid and custom guide snapping remain under Grid / units. The two canvas toggles are saved per user.

## Precision layout

- **Resize freely.** Select a folder. Drag an edge to change one dimension, a corner to scale both proportionally, or Shift-drag a corner for independent width and height. In Ctrl+E, clear Keep proportions for separate percentages. Rotated frames preserve their transformed corners. Photos refit to frames, text reflows and point sizes follow the local height. Check crops and text overflow before print.
- **Fractional sizes.** In Properties, enter up to two decimal places for text, selected words (Size) and line weights. Values range from 0.01 to 500 pt. Scaling retains additional precision internally.
- **Align & distribute.** Ctrl-click rows in Layers and press Ctrl+Shift+A. Choose selection, last selected key layer, spread, margins or one page. The key remains stationary during alignment. Folders move as units. Select a folder or its children separately. Hidden rows and template title slots cannot be arranged directly.
- **Spacing.** Distribute by centers or corresponding edges, equalize gaps, or enter a fixed gap in the current unit. Distribution across a selection normally needs three items. Exact gaps need two. Use Keep step to combine operations, Show original to compare and Reset to start over. Apply commits the whole arrangement as one undo step.

## Layered editing

- **Folders.** Ctrl-click sibling rows and choose Group (Ctrl+Shift+G). Group an existing folder to nest it, up to 16 levels. Double-click folders to collapse or expand. Use Move to for another folder or the top level. Ungroup (Ctrl+Shift+U) keeps the contents. Drag rows within a folder to reorder. Lock and visibility apply to descendants. Delete only removes empty folders.
- **Transform a folder.** Select its row, then drag inside the dashed outline to move, a corner to resize proportionally, or the amber handle to rotate. Shift snaps turns to 15°. Ctrl+E accepts an exact percentage and relative rotation around the center. Esc cancels a drag. Each completed transform is one undo step. All descendants move together, including hidden layers. Unlock or unpin members and move fixed template title slots outside the group first. Keep frames inside the spread and preflight rotated edges before printing.
- **Edit text in place.** Double-click an unlocked text box on the canvas to position the caret, or select the layer and press F2 to replace all its text. Drag to select words. Use Ctrl+B, Ctrl+I or Ctrl+U. Press Enter for another line, Ctrl+Enter or Done to apply, and Esc to discard. Overflow means the text exceeds its printed frame. Use Ctrl+E after editing to adjust typography, individual colors or point sizes. Double-click a layer row to open its properties.
- **Navigation.** Use the wheel to zoom around the pointer from 25% to 800% of fit. Hold Space and drag on the canvas, or drag with the middle mouse button. Ctrl++ and Ctrl+- zoom at the center. Fit (Ctrl+0) recenters. Navigation stays local to the editor.

## Precision editing

- **Guides.** Drag a ruler onto the sheet for a horizontal or vertical guide. Ctrl-drag across the sheet to draw any angle. Hold Shift while drawing to constrain to the nearest axis. Add guide accepts exact X, Y and clockwise degrees. Drag purple guides to move them, right-click to delete one or choose Design → Clear sheet guides. Enable snapping under Grid / units. Alt bypasses snapping during movement. Guides belong to one sheet and stay out of exported artwork.
- **Transform.** Select a photo, text box or shape. Drag any square handle to resize or the amber circle to rotate. Shift on a corner preserves proportions and Shift on the rotation handle snaps to 15° steps. Esc cancels an active drag. Ctrl+E allows exact angles and dimensions. Photos retain their crop settings and fill the new rectangle. Resizing a text box reflows its contents. The outside trim clips rotated artwork. Check Preflight for overflow before sending a proof.
- **Typography.** Text boxes support an installed font family, weight, italic, underline, point size, tracking in thousandths of an em, line spacing and horizontal and vertical alignment. The preview flags text that exceeds the box. Box defaults and inline overrides can be combined. Fonts are referenced by name, so install matching fonts on each workstation and verify glyphs and line breaks. Template titles and captions retain their own styles.
- **Layers.** The frontmost item appears first. Drag rows to reorder, or use Up, Down and the context menu. Check a row to show it. A diamond means the item is locked or pinned. Double-click for properties. Ctrl+D duplicates artwork, Ctrl+Shift+H toggles visibility, and Ctrl+Shift+L locks or unlocks it. Unlocking a pinned photo removes its pin. The template title and ornaments occupy a shared slot. It supports visibility, ordering, locking and group opacity. Edit its wording with Title. Use a separate text box for freely positioned titles. Hidden layers are excluded from proofs and print, but their source files remain in the editable book.

## Working with the layout editor

1. Use **New** to select a standard size or enter custom single-page dimensions from 50 to 600 mm per edge. The inch, centimetre and millimetre selectors change display units. Internal dimensions remain in micrometres. **Grid / units** (Ctrl+G) adjusts units, grid spacing, snap and safe margins on an existing book. Safe margins and the fold never print.
2. Import photos and select the target sheet from the thumbnails. Open **Page layouts** (Ctrl+L). Choose a cover, left page, right page or both. Reflow existing frames, replace with a selection or fill from unused photos. Select Balanced, Landscape, Portrait or Mixed and choose 1–12 photos per page. Both pages use the same count. Choose each side separately for different counts or styles. Use different counts on blank sides before adding crossing photos. Manual double-click placement and Wedding templates retain their own smaller limits.
3. Use **Text** for headings, subheadings and wrapping paragraphs. **Shapes** adds rectangles, rounded rectangles, ellipses, triangles and lines. Enter dimensions and color, then drag to position. Double-click to edit. Alt-click through an overlay to select a photo. Use Layers to select and reorder overlapping artwork. Make text boxes tall enough for all lines. Check for clipped text visually.
4. **Properties / opacity** (Ctrl+E) edits the selected element. Click empty canvas first to adjust the sheet title group. Choose uniform opacity, horizontal or vertical linear fade, or a radial gradient. Percentages range from fully transparent (0) to opaque (100). Reverse the endpoints to reverse a fade. The caption follows its photo. Gradient masks rasterize at up to 300 ppi.
5. **Proof PDF** offers individual pages and double-width interior spreads. Export also offers single-page and spread RGB JPEG folders at 300 ppi. Covers remain separate. The CMYK workflow follows the binding specification.

## Face-aware crops

Select a photo frame on the canvas, then use Edit → Face-aware crop • selection. Album mode skips locked sheets, pinned frames and existing non-default crop positions or zoom. Review the original on the left and proposal on the right. Switch sheets in the dropdown and check flagged frames before applying. Undo restores the entire batch.

The embedded [pico](https://github.com/nenadmarkus/pico/tree/6ed0feb156a66965b0383fa0e1f5cf2573239567/core) runtime and facefinder model run locally on upright proxies. The position search keeps zoom fixed and considers padded detections, captions and the fold. Small or turned faces can be missed. Decorative masks require manual review. No face identity or detection data is saved. See pico/PICO-LICENSE.txt.

## Binding and print output

Use Export → Binding & CMYK production. The calculator excludes both covers, counts two interior pages per leaf and uses millimetres. Measure materials first.

- Perfect and case binding use either leaf count × sheet caliper or the measured block. Layflat requires the measured block. Add twice the board thickness and the signed supplier adjustment. Case binding requires boards.
- Cover trim width equals two page widths plus spine, two hinges and two turn-ins. Height equals page height plus two turn-ins. Back is left, front right. The panel size is the page trim. Hinges and turn-ins use the front theme paper color. No automatic board overhang. Spine lettering needs at least 5 mm.
- Saddle stitch has no spine and requires a multiple of four interior pages. Interior PDFs are in reading order, with whole spreads for layflat. Imposition and creep are external.

Select a trusted, licensed CMYK printer ICC profile and confirm the settings. Resolve blank sheets and images under 250 effective ppi. Choose a parent directory without an existing Omega-CMYK folder. It receives cover.pdf, interior.pdf and job.json with calculated dimensions in micrometres, hashes and processing settings. Settings apply only to this job. The editor keeps originals unchanged.

Output is 300 ppi raster PDF with embedded ICCBased CMYK, explicit trim and bleed boxes, and edge-repeated bleed. LittleCMS converts the sRGB rendering with relative colorimetric intent and black point compensation. Untagged images are assumed sRGB. Black text is profile-converted, with no K-only guarantee. No PDF/X certification, spot channels or vector text. Maximum 80 megapixels per sheet. Verify ink limits, typography, trim, folds and color on a physical bound sample before production.

## Design a wedding album

- Select photographs with Shift or Ctrl. Use **Assign event** for chapters such as Ceremony and Reception. Chapters appear in order of first import. Untagged photos form one group. Star favorite photos to favor larger frames.
- Choose a blank cover or spread and select photos in the library. **Wedding templates** (Ctrl+T) previews matching arrangements. On a populated sheet it reflows the existing photos. Choose from 10 cover and 24 interior treatments across ten palettes. Enter names and a date or location. Choose a thumbnail, inspect the actual crop, then apply. Untouched originals remain embedded. Use Crop / caption to refine positions.
- **Auto design** (Ctrl+Shift+D) compares Minimal, Story and Editorial density targets. Switch the preset to regenerate the preview. Inspect each sheet in the filmstrip. Choose import order or filename order within events. Slot assignment may rearrange photos within one spread. Variation nudges competing layouts. Allow photos across the fold only for appropriate binding. Run the separate face-aware crop command after approving the draft.
- **Use unused photos only** fills available blanks and adds spreads as needed. Rebuild replaces ordinary interiors, consolidating repeats. Both modes protect covers, locked sheets and spreads containing pinned photos, titles, captions or custom crops. Review the preview and confirm once to create one undo operation. Manual removal or subsequent edits can change the design.
- Layout scoring combines crop loss, effective resolution, favorite prominence, order and repeated motif penalties. A subset solver matches photos to slots, then dynamic programming groups adjacent photos within each chapter. The book stores the resulting frame geometry, style, event tags and favorites. Preview and proof share the same renderer.

## Make a first book

1. Start the editor with a 210 mm square four-page book, or use File → New for custom dimensions. The first and last sheets are individual covers. The middle sheet spans two facing pages.
2. Import JPEG or PNG photographs. TIFF depends on the Qt image format plugin. Select a sheet and drag a photograph onto the canvas. Dropping onto an existing frame replaces the photo. Double-click a thumbnail to use it in the selected frame. Click empty canvas to clear the selection.
3. Add up to four photographs with basic placement, or select up to six for Wedding templates. Select a frame for Crop / caption. Horizontal and vertical position range from 0 to 1 over the available crop travel. Edit → Pin protects a frame from reflow. Album → Lock protects the whole sheet.
4. Use Auto design to preview the interiors or add spreads and arrange them manually.
5. For class albums import strictly matched photos first. Choose Album → Review school roster. Supply UTF-8 CSV or XLSX sheet1 with columns `id,name,photo,class` in order. Use text IDs, full filenames and values without formulas. Review every match. Confirming appends locked 12-person spreads in roster order. Remove unused blank spreads before export.
6. Save as .ophoto. Embedded originals are private. Share the PDF instead of the editable archive. Check names, crops, font coverage, title fit and the centre fold visually. The dashed 5 mm guides are screen-only.
7. Preflight warns below 250 ppi. The optional 300 ppi RGB JPEG export blocks empty sheets and low resolution, then stages separate covers and interior spreads plus a hash manifest in a new directory.

## Build and test

Use C++20, CMake 3.22+, Qt 6 Widgets and libzip with its CMake configuration. On Debian 13 install qt6-base-dev, qt6-image-formats-plugins, libzip-dev, liblcms2-dev, ninja-build and qpdf. On Windows use Visual Studio 2022 x64, Qt 6.8.3 MSVC, vcpkg libzip:x64-windows lcms:x64-windows and the vcpkg toolchain as shown in the workflow.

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
omega-photobook-cli export album.ophoto --preset proof-spreads --output spreads.pdf
omega-photobook-cli export album.ophoto --preset lab-pages --output pages
omega-photobook-cli export album.ophoto --preset lab-spreads --output delivery
```

## Constraints and remaining work

- v6/v7 ZIP schema stores a JSON manifest and SHA-256 keyed original bytes. The working set is memory resident. Keep embedded source bytes under 1008 MiB, 128 MiB per image and 62 MP per decoded photo. Keep backups. Use trusted inputs. Save before imports. Every minute, Studio attempts a separate local recovery snapshot for each changed album, including background tabs. Relaunch to review available snapshots. Run one editor instance at a time.
- Perspective transforms, linked files, a durable edit journal, a disk catalog and bounded background workers remain pending. Larger libraries and high-resolution exports can block the UI. Qt uses installed fonts and local image plugins.
- This is a proof workflow. Complete shop profile calibration, revision approval locking and independent standards validation before any production pilot. Validate on Windows and low-memory hardware. Complete distribution notices, dependency audit, SBOM, signed installer and operator acceptance before release.

## Source and license

GPL-3.0-or-later. See LICENSE. The sdk folder contains the unmodified foundation UUID and geometry sources and headers from [Omega Graphics Studio](https://github.com/pastemedia/Omega-Graphics-Studio-/tree/69828cfac933ccaa9cd1ce05b35ab9e77104aa32/core/foundation), GPL-3.0-or-later. This subset supplies identifiers and physical unit conversion. Qt currently supplies drawing and PDF generation. Full Graphics Studio document and rendering integration remains to be validated. External dependencies include Qt 6 and libzip under their respective licenses.
