"""Replace the program icons of Kunch PDF with Microsoft Fluent UI System Icons.

Fluent UI System Icons are the icons of Windows 11 apps. They are published by
Microsoft under the MIT License (https://github.com/microsoft/fluentui-system-icons).
The 20 px "regular" drawings are used; a few status icons use the "filled" drawings.

The icons are drawn in a dark grey. In the dark theme the program recolours every
dark grey icon to a light grey when it shows it (pdfwidgetutils.cpp), so one set
serves both themes. Status icons keep their colour in both themes.

Get the icon package once, then run this script from the repository root:

    npm pack @fluentui/svg-icons@1.1.348 --pack-destination <folder>
    tar -xzf <folder>/fluentui-svg-icons-1.1.348.tgz -C <folder>
    python kunch/modern_icons.py <folder>/package/icons

Run it again after taking a new upstream release, if upstream changed icons.
The script stops with a list when an icon of the program has no Fluent icon
assigned, or an assigned Fluent icon does not exist.
"""

import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

INK = "#242424"

# Colours of status icons. They read well on light and dark backgrounds.
STATUS = {
    "error": "#D13438",
    "warning": "#E3A21A",
    "ok": "#13A10E",
    "info": "#2A82DA",
}

# A value is a Fluent icon name (20 px, regular), or a tuple
# (name, "filled") or (name, "filled", colour).
ICONS = {
    "Pdf4QtLibGui/resources": {
        "annot-ellipse": "circle",
        "annot-freehand-curve": "inking_tool",
        "annot-inline-text": "textbox",
        "annot-polygon": "pentagon",
        "annot-polyline": "data_line",
        "annot-rectangle": "rectangle_landscape",
        "annot-sticky-note": "note",
        "annot-straight-line": "line",
        "book": "info",
        "bookmark": "bookmark",
        "bookmark-next": "arrow_circle_down",
        "bookmark-previous": "arrow_circle_up",
        "bubble": "comment",
        "cache": "database",
        "certificate-manager": "certificate",
        "close": "dismiss",
        "cms": "color",
        "copy-text": "copy",
        "create-bitonal-document": "circle_half_fill",
        "deselect-text": "select_all_off",
        "encryption": "lock_closed",
        "engine": "developer_board",
        "extract-image": "save_image",
        "find-advanced": "search_settings",
        "find-next": "arrow_down",
        "find-previous": "arrow_up",
        "find": "search",
        "form-settings": "form",
        "highlight": "highlight",
        "hyperlink": "link",
        "info": "document_bullet_list",
        "insert-page-numbers": "document_page_number",
        "invert-colors": "dark_theme",
        "magnifier": "search_square",
        "next-end": "chevron_double_down",
        "next-page": "chevron_down",
        "next": "arrow_down",
        "ocr": "scan_text",
        "open": "folder_open",
        "optimize": "top_speed",
        "outline": "text_bullet_list_tree",
        "page": "document",
        "pause": "pause",
        "pce-align-bottom": "align_bottom",
        "pce-align-h-center": "align_center_horizontal",
        "pce-align-left": "align_left",
        "pce-align-right": "align_right",
        "pce-align-top": "align_top",
        "pce-align-v-center": "align_center_vertical",
        "pce-apply-changes": "checkmark",
        "pce-center-h": "center_horizontal",
        "pce-center-v": "center_vertical",
        "pce-center-vh": "squares_nested",
        "pce-layout-form": "form",
        "pce-layout-grid": "grid",
        "pce-layout-h": "layout_column_three",
        "pce-layout-v": "layout_row_three",
        "pce-same-height": "auto_fit_height",
        "pce-same-size": "square_width_height",
        "pce-same-width": "auto_fit_width",
        "pce-select-brush": "paint_bucket",
        "pce-select-color": "color",
        "pce-select-font": "text_font",
        "pce-select-pen": "pen",
        "placeholder": "square_hint",
        "play": "play",
        "plugins": "puzzle_piece",
        "previous-page": "chevron_up",
        "previous-start": "chevron_double_up",
        "previous": "arrow_up",
        "print": "print",
        "quit": "sign_out",
        "redo": "arrow_redo",
        "rendering-errors": "warning",
        "rendering": "paint_brush",
        "result-error": ("error_circle", "filled", STATUS["error"]),
        "result-information": ("info", "filled", STATUS["info"]),
        "result-ok": ("checkmark_circle", "filled", STATUS["ok"]),
        "result-warning": ("warning", "filled", STATUS["warning"]),
        "rotate-left": "arrow_rotate_counterclockwise",
        "rotate-right": "arrow_rotate_clockwise",
        "sanitize-document": "broom",
        "save-as": "save_edit",
        "save": "save",
        "screenshot-tool": "screenshot",
        "security": "shield",
        "select-all-text": "select_all_on",
        "select-table": "table",
        "select-text": "cursor",
        "send-mail": "mail",
        "settings": "settings",
        "shading": "color_fill",
        "shortcuts": "keyboard",
        "sticky-comment": "comment",
        "sticky-help": "question_circle",
        "sticky-insert": "text_add",
        "sticky-key": "key",
        "sticky-new-paragraph": "arrow_enter_left",
        "sticky-note": "note",
        "sticky-paragraph": "text_paragraph",
        "panel-left": "panel_left",
        "more": "more_horizontal",
        "document-pdf": "document_pdf",
        "sidebar-annotations": "note",
        "sidebar-attachment": "attach",
        "sidebar-favourites": "bookmark_multiple",
        "sidebar-outline": "text_bullet_list_tree",
        "sidebar-signature": "signature",
        "sidebar-speech": "read_aloud",
        "sidebar-thumbnails": "document_one_page_multiple",
        "sidebar-visibility": "layer",
        "signature": "signature",
        "speech": "read_aloud",
        "squiggly": "line_style_sketch",
        "stop": "stop",
        "strikeout": "text_strikethrough",
        "synchronize": "arrow_sync",
        "ui": "window_brush",
        "underline": "text_underline",
        "undo": "arrow_undo",
        "user": "person",
        "wallet": "heart",
        "web": "code",
        "zoom-fit-horizontal": "arrow_autofit_width",
        "zoom-fit-vertical": "arrow_autofit_height",
        "zoom-fit": "page_fit",
        "zoom-in": "zoom_in",
        "zoom-out": "zoom_out",
    },
    "Pdf4QtPageMaster/resources": {
        "about": "info",
        "bookmark": "bookmark",
        "clear-recent": "history_dismiss",
        "clear-search": "dismiss",
        "clear": "delete",
        "clone-selection": "copy_add",
        "close": "dismiss",
        "copy": "copy",
        "crop-pages": "crop",
        "cut": "cut",
        "details-view": "apps_list_detail",
        "get-source": "code",
        "group": "group",
        "insert-empty-page": "document_add",
        "insert-image": "image_add",
        "insert-page-from-pdf": "document_pdf",
        "insert-pdf-pages": "document_arrow_right",
        "invert-selection": "select_object",
        "load-checkpoint": "history",
        "make-separated-document-from-groups": "group_list",
        "make-separated-document": "document_split_hint",
        "make-united-document": "merge",
        "open-workspace": "folder_open",
        "open": "add",
        "page-geometry": "ruler",
        "paste": "clipboard_paste",
        "prepare-icon-theme": "paint_brush",
        "properties": "document_bullet_list",
        "redo": "arrow_redo",
        "regroup-alternating-reversed": "arrow_repeat_all",
        "regroup-alternating": "arrow_shuffle",
        "regroup-even-odd": "number_symbol",
        "regroup-outline": "text_bullet_list_tree",
        "regroup-pairs": "layout_column_two",
        "regroup-reverse": "arrow_sort",
        "remove-selection": "delete",
        "rename-group": "rename",
        "replace-selection": "arrow_swap",
        "reset-rotation": "arrow_reset",
        "restore-removed-items": "delete_arrow_back",
        "reverse-order": "arrow_sort",
        "rotate-left": "arrow_rotate_counterclockwise",
        "rotate-right": "arrow_rotate_clockwise",
        "save-checkpoint": "flag",
        "save-workspace": "save",
        "select-all": "select_all_on",
        "select-even": "checkbox_2",
        "select-landscape": "rectangle_landscape",
        "select-none": "select_all_off",
        "select-odd": "checkbox_1",
        "select-page-range": "document_page_number",
        "select-portrait": "rectangle_portrait",
        "select-visible": "eye",
        "show-document-title": "text_header_1",
        "sort-file-name": "text_sort_ascending",
        "sort-page-number": "number_row",
        "sort-source": "arrow_sort_down_lines",
        "sort-type": "arrow_sort_up_lines",
        "split": "split_horizontal",
        "undo": "arrow_undo",
        "ungroup": "group_dismiss",
        "wallet": "heart",
        "zoom-in": "zoom_in",
        "zoom-out": "zoom_out",
    },
    "Pdf4QtDiff/resources": {
        "about": "info",
        "close": "dismiss",
        "compare": "column_double_compare",
        "create-compare-report": "document_text",
        "display-differences": "highlight",
        "display-markers": "location",
        "filter-images": "image",
        "filter-page-movement": "arrow_move",
        "filter-shading": "color_fill",
        "filter-text": "text_t",
        "filter-vector-graphics": "shapes",
        "get-source": "code",
        "next-diff": "arrow_down",
        "open-left": "panel_left_add",
        "open-right": "panel_right_add",
        "prev-diff": "arrow_up",
        "save-diff-to-xml": "save",
        "show-p-with-diff": "document_search",
        "synchronize-view": "arrow_sync",
        "view-differences": "glance",
        "view-left": "panel_left",
        "view-overlay": "layer",
        "view-right": "panel_right",
        "wallet": "heart",
    },
    "Pdf4QtEditorPlugins/AudioBookPlugin": {
        "activate-selection": "checkbox_checked",
        "clear": "delete",
        "create-audio-book": "headphones",
        "create-text-stream": "text_description",
        "deactivate-selection": "checkbox_unchecked",
        "move-selection-down": "arrow_down",
        "move-selection-up": "arrow_up",
        "restore-original-text": "arrow_reset",
        "select-by-contained-text": "text_t",
        "select-by-page-list": "document_page_number",
        "select-by-rectangle": "select_object",
        "select-by-regular-expression": "code",
        "synchronize-from-graphics-to-table": "arrow_sync",
        "synchronize-from-table-to-graphics": "arrow_sync_circle",
    },
    "Pdf4QtEditorPlugins/DimensionsPlugin": {
        "angle": "triangle",
        "area": "square_hint",
        "calibrate": "target",
        "clear-dimensions": "delete",
        "convert-to-annotations": "note_add",
        "export-measurements": "arrow_export",
        "linear-horizontal": "arrow_autofit_width",
        "linear-vertical": "arrow_autofit_height",
        "linear": "ruler",
        "perimeter": "pentagon",
        "rectangle-area": "square",
        "rectangle-perimeter": "rectangle_landscape",
        "scale": "scale_fill",
        "settings": "settings",
        "show-dimensions": "eye",
    },
    "Pdf4QtEditorPlugins/EditorPlugin": {
        "accept-mark": "checkmark_circle",
        "activate": "edit",
        "clear": "delete",
        "create-dot": "circle_small",
        "create-freehand-curve": "inking_tool",
        "create-horizontal-line": "line_horizontal_1",
        "create-line": "line",
        "create-multiple": "square_multiple",
        "create-no-mark": "dismiss",
        "create-rectangle": "rectangle_landscape",
        "create-rounded-rectangle": "square",
        "create-svg-image": "image",
        "create-text": "text_t",
        "create-vertical-line": "divider_tall",
        "create-yes-mark": "checkmark",
        "reject-mark": "dismiss_circle",
    },
    "Pdf4QtEditorPlugins/ObjectInspectorPlugin": {
        "object-inspector": "window_dev_tools",
        "object-statistics": "data_bar_vertical",
    },
    "Pdf4QtEditorPlugins/OutputPreviewPlugin": {
        "ink-coverage": "drop",
        "preview": "glance",
    },
    "Pdf4QtEditorPlugins/RedactPlugin": {
        "redact-create-document": "document_lock",
        "redact-page": ("document", "filled"),
        "redact-rectangle": ("rectangle_landscape", "filled"),
        "redact-text-selection": "eraser",
        "redact-text": "eraser_tool",
    },
    "Pdf4QtEditorPlugins/ScannerPlugin": {
        "scan": "scan",
    },
    "Pdf4QtEditorPlugins/SignaturePlugin": {
        "accept-mark": "checkmark_circle",
        "activate": "signature",
        "certificates": "certificate",
        "clear": "delete",
        "create-dot": "circle_small",
        "create-freehand-curve": "inking_tool",
        "create-horizontal-line": "line_horizontal_1",
        "create-line": "line",
        "create-no-mark": "dismiss",
        "create-rectangle": "rectangle_landscape",
        "create-rounded-rectangle": "square",
        "create-svg-image": "image",
        "create-text": "text_t",
        "create-vertical-line": "divider_tall",
        "create-yes-mark": "checkmark",
        "reject-mark": "dismiss_circle",
        "sign-digitally": "shield_checkmark",
        "sign-electronically": "signature",
    },
    "Pdf4QtEditorPlugins/SoftProofingPlugin": {
        "gamut-checking": "color",
        "settings": "settings",
        "soft-proofing": "print",
    },
}


def fluent_svg(icons_dir, value):
    if isinstance(value, str):
        value = (value,)
    name = value[0]
    style = value[1] if len(value) > 1 else "regular"
    colour = value[2] if len(value) > 2 else INK
    path = os.path.join(icons_dir, f"{name}_20_{style}.svg")
    if not os.path.isfile(path):
        return None, f"{name}_20_{style}"
    with open(path, encoding="utf-8") as f:
        svg = f.read().strip()
    # The drawings have no colour of their own: set it on the root element.
    svg = re.sub(r"<svg\b", f'<svg fill="{colour}"', svg, count=1)
    return svg + "\n", None


def main():
    if len(sys.argv) != 2:
        print(__doc__)
        sys.exit(2)
    icons_dir = sys.argv[1]
    problems = []
    written = 0
    for folder, icons in ICONS.items():
        directory = os.path.join(ROOT, folder)
        present = {f[:-4] for f in os.listdir(directory) if f.endswith(".svg") and not f.startswith("app-")}
        for name in sorted(present - set(icons)):
            problems.append(f"{folder}/{name}.svg has no Fluent icon assigned")
        for name in sorted(set(icons) - present):
            problems.append(f"{folder}/{name}.svg is assigned but is not in the program")
        for name, value in icons.items():
            if name not in present:
                continue
            svg, missing = fluent_svg(icons_dir, value)
            if missing:
                problems.append(f"{folder}/{name}.svg: Fluent icon {missing} does not exist")
                continue
            target = os.path.join(directory, name + ".svg")
            with open(target, encoding="utf-8", errors="ignore") as f:
                if f.read() == svg:
                    continue
            with open(target, "w", encoding="utf-8", newline="\r\n") as f:
                f.write(svg)
            written += 1
    if problems:
        print("\n".join(problems))
        sys.exit(1)
    print(f"{written} icons written")


if __name__ == "__main__":
    main()
