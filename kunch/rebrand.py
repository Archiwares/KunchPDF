"""Rename the user-visible parts of PDF4QT to Kunch PDF.

Run from the repository root after merging a new upstream release:
    python kunch/rebrand.py
It is safe to run twice: a replacement whose old text is gone and whose new text is
present is skipped. Internal names (libraries, .exe files, macros, file formats) stay
as upstream has them, so upstream changes keep merging cleanly.
"""
import re
import sys
import uuid
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
FORK_URL = "https://github.com/Archiwares/KunchPDF"
ORG = "KunchPDF"
NS = uuid.uuid5(uuid.NAMESPACE_DNS, "kunchpdf.archiwares.github.io")

EDITOR, VIEWER, PAGEMASTER, DIFF, LAUNCHPAD = (
    "Kunch PDF", "Kunch PDF Viewer", "Kunch PDF Page Master", "Kunch PDF Compare", "Kunch PDF LaunchPad")

# Names of the settings files. They are kept, so nobody loses the settings.
PAGEMASTER_SETTINGS, DIFF_SETTINGS = "Kunch PDF PageMaster", "Kunch PDF Diff"

ABOUT_OLD = ("&lt;span style=&quot; font-weight:600;&quot;&gt;PdfForQtViewer&lt;/span&gt;&lt;/p&gt;"
             "&lt;p&gt;Copyright 2018-2026 Jakub Melka. All rights reserved.&lt;/p&gt;")
ABOUT_NEW = ("&lt;span style=&quot; font-weight:600;&quot;&gt;Kunch PDF&lt;/span&gt;&lt;/p&gt;"
             "&lt;p&gt;Kunch PDF is based on PDF4QT. Copyright 2018-2026 Jakub Melka and Contributors. "
             "Licensed under the MIT License.&lt;/p&gt;")

# file -> list of (old, new)
EDITS = {
    # Program names, shown in title bars, the taskbar and dialogs. The organization
    # name also decides where the settings are kept, apart from any PDF4QT install.
    "Pdf4QtEditor/main.cpp": [('"MelkaJ"', f'"{ORG}"'), ('"PDF4QT Editor"', f'"{EDITOR}"')],
    "Pdf4QtLibGui/main.cpp": [('"MelkaJ"', f'"{ORG}"'), ('"PDF4QT Editor"', f'"{EDITOR}"')],
    "Pdf4QtViewer/main.cpp": [('"MelkaJ"', f'"{ORG}"'), ('"PDF4QT Viewer"', f'"{VIEWER}"')],
    "Pdf4QtPageMaster/main.cpp": [('"MelkaJ"', f'"{ORG}"'), ('setApplicationName("PDF4QT PageMaster")', f'setApplicationName("{PAGEMASTER_SETTINGS}")'),
                                  ('"PDF4QT PageMaster"', f'"{PAGEMASTER}"')],
    "Pdf4QtDiff/main.cpp": [('"MelkaJ"', f'"{ORG}"'), ('setApplicationName("PDF4QT Diff")', f'setApplicationName("{DIFF_SETTINGS}")'),
                            ('"PDF4QT Diff"', f'"{DIFF}"')],
    "Pdf4QtLaunchPad/main.cpp": [('"MelkaJ"', f'"{ORG}"'), ('"PDF4QT LaunchPad"', f'"{LAUNCHPAD}"'),
                                 ("open in PDF4QT Viewer.", f"open in {VIEWER}.")],
    "PdfTool/main.cpp": [('"MelkaJ"', f'"{ORG}"')],
    # The OCR models are shared by all programs of the suite under the editor's name
    "Pdf4QtLibCore/sources/pdfocrmodelmanager.cpp": [
        ('QStringLiteral("PDF4QT Editor")', f'QStringLiteral("{EDITOR}")'),
        ('QLatin1String("MelkaJ")', f'QLatin1String("{ORG}")')],
    "Pdf4QtLibCore/sources/pdfocrmodelmanager.h": [('(organization "MelkaJ")', f'(organization "{ORG}")')],
    # Producer written into saved PDFs and OCR exports
    "Pdf4QtLibCore/sources/pdfconstants.h": [('"PDF4QT " PDF4QT_PROJECT_VERSION', '"Kunch PDF " PDF4QT_PROJECT_VERSION')],
    "Pdf4QtLibCore/sources/pdfocrexport.cpp": [('QStringLiteral("PDF4QT"));', 'QStringLiteral("Kunch PDF"));')],
    "Pdf4QtLibCore/sources/pdfocrproject.cpp": [("not a PDF4QT OCR project", "not a Kunch PDF OCR project")],
    # Texts of the OCR tools
    "Pdf4QtLibGui/pdfocrbatchdialog.cpp": [("created by PDF4QT", "created by Kunch PDF")],
    "Pdf4QtLibGui/pdfocrdocumentdialog.cpp": [("created by PDF4QT", "created by Kunch PDF"),
                                              ("Otsu (PDF4QT)", "Otsu (Kunch PDF)"),
                                              ("PDF4QT OCR project", "Kunch PDF OCR project")],
    "Pdf4QtLibGui/pdfscanpreparationdialog.cpp": [("OCR layer of PDF4QT", "OCR layer of Kunch PDF"),
                                                  ("OCR of PDF4QT", "OCR of Kunch PDF")],
    "PdfTool/pdftoolocr.cpp": [("created by PDF4QT", "created by Kunch PDF")],
    "Pdf4QtLibGui/pdfsidebarwidget.cpp": [('"%1/PDF4QT/Attachments/%2"', '"%1/KunchPDF/Attachments/%2"')],
    # Website buttons open the fork, which links back to PDF4QT
    "Pdf4QtLibGui/pdfprogramcontroller.cpp": [('QUrl("https://github.com/JakubMelka/PDF4QT")', f'QUrl("{FORK_URL}")')],
    "Pdf4QtDiff/mainwindow.cpp": [('QUrl("https://github.com/JakubMelka/PDF4QT")', f'QUrl("{FORK_URL}")')],
    "Pdf4QtPageMaster/mainwindow.cpp": [('QUrl("https://github.com/JakubMelka/PDF4QT")', f'QUrl("{FORK_URL}")')],
    # About boxes keep the original copyright and MIT notice
    "Pdf4QtLibGui/pdfaboutdialog.ui": [(ABOUT_OLD, ABOUT_NEW)],
    "Pdf4QtDiff/aboutdialog.ui": [(ABOUT_OLD, ABOUT_NEW)],
    "Pdf4QtPageMaster/aboutdialog.ui": [(ABOUT_OLD, ABOUT_NEW)],
    # Windows installer
    "WixInstaller/Product.wxs.in": [
        ('Name="PDF4QT" Language', 'Name="Kunch PDF" Language'),
        ('Manufacturer="Jakub Melka"', 'Manufacturer="Kunch PDF"'),
        ("A newer version of PDF4QT is already installed.", "A newer version of Kunch PDF is already installed."),
        ('Title="PDF4QT"', 'Title="Kunch PDF"'),
        ('<Directory Id="INSTALLFOLDER" Name="PDF4QT" />', '<Directory Id="INSTALLFOLDER" Name="Kunch PDF" />'),
        ('<Directory Id="ProgramMenuDir" Name="PDF4QT">', '<Directory Id="ProgramMenuDir" Name="Kunch PDF">'),
        ('Name="PDF4QT Editor" Description="Advanced PDF editor"', f'Name="{EDITOR}" Description="View, edit, sign and OCR PDF documents"'),
        ('Name="PDF4QT Viewer"', f'Name="{VIEWER}"'),
        ('Name="PDF4QT PageMaster"', f'Name="{PAGEMASTER}"'),
        ('Name="PDF4QT Diff"', f'Name="{DIFF}"'),
        ("'pdf4qt_default_editor.pdf' Description='PDF Document'", "'kunchpdf_default_editor.pdf' Description='Kunch PDF Document'"),
    ],
    "AppxManifest.xml.in": [
        ('Name="JakubMelka.PDF4QT"', 'Name="KunchPDF.KunchPDF"'),
        ("<DisplayName>PDF4QT</DisplayName>", "<DisplayName>Kunch PDF</DisplayName>"),
        ("<PublisherDisplayName>Jakub Melka</PublisherDisplayName>", "<PublisherDisplayName>Kunch PDF</PublisherDisplayName>"),
        ("power and versatility of PDF4QTs suite", "power and versatility of the Kunch PDF suite"),
        ('DisplayName="PDF4QT Editor"', f'DisplayName="{EDITOR}"'),
        ('DisplayName="PDF4QT Viewer"', f'DisplayName="{VIEWER}"'),
        ('DisplayName="PDF4QT PageMaster"', f'DisplayName="{PAGEMASTER}"'),
        ('DisplayName="PDF4QT Diff"', f'DisplayName="{DIFF}"'),
    ],
}

def crlf(*lines):
    return "\r\n".join(lines)


# The full editor alone takes the .pdf default; the viewer is only offered under "Open with".
# Installing the same version again replaces the installed one instead of adding a second copy.
EDITS["WixInstaller/Product.wxs.in"] += [
    ("<MajorUpgrade DowngradeErrorMessage=", '<MajorUpgrade AllowSameVersionUpgrades="yes" DowngradeErrorMessage='),
    (crlf("        </ProgId>",
          "      </Component>",
          "    </ComponentGroup>",
          "  </Fragment>",
          "",
          "  <Fragment>",
          '    <Icon Id="PDF4QT_VP_Icon.exe"'),
     crlf("        </ProgId>",
          '        <RegistryValue Root="HKCR" Key=".pdf\\OpenWithProgids" Name="kunchpdf_default_editor.pdf" Type="string" Value="Kunch PDF" />',
          "      </Component>",
          "    </ComponentGroup>",
          "  </Fragment>",
          "",
          "  <Fragment>",
          '    <Icon Id="PDF4QT_VP_Icon.exe"')),
    (crlf("        <ProgId Id='pdf4qt_default_viewer.pdf' Description='PDF Document'>",
          "          <Extension Id='pdf' ContentType='application/pdf'>",
          "            <Verb Id='open' Command='Open' TargetFile='filPdf4QtViewer' Argument='\"%1\"' />",
          "          </Extension>",
          "        </ProgId>"),
     crlf('        <RegistryValue Root="HKCR" Key="kunchpdf_default_viewer.pdf" Type="string" Value="Kunch PDF Document" />',
          '        <RegistryValue Root="HKCR" Key="kunchpdf_default_viewer.pdf\\shell\\open\\command" Type="string" Value="&quot;[#filPdf4QtViewer]&quot; &quot;%1&quot;" />',
          '        <RegistryValue Root="HKCR" Key=".pdf\\OpenWithProgids" Name="kunchpdf_default_viewer.pdf" Type="string" Value="Kunch PDF Viewer" />')),
]

# Name and version inside each .exe (shown by "Open with", Task Manager and Properties)
RC_PROGRAMS = {
    "Pdf4QtEditor": EDITOR,
    "Pdf4QtViewer": VIEWER,
    "Pdf4QtPageMaster": PAGEMASTER,
    "Pdf4QtDiff": DIFF,
    "Pdf4QtLaunchPad": LAUNCHPAD,
}
RC_TEMPLATE = """IDI_ICON1               ICON    DISCARDABLE     "app-icon.ico"

1 VERSIONINFO
FILEVERSION {commas}
PRODUCTVERSION {commas}
FILEFLAGSMASK 0x3fL
FILEFLAGS 0x0L
FILEOS 0x40004L
FILETYPE 0x1L
FILESUBTYPE 0x0L
BEGIN
    BLOCK "StringFileInfo"
    BEGIN
        BLOCK "040904b0"
        BEGIN
            VALUE "CompanyName", "Kunch PDF"
            VALUE "FileDescription", "{name}"
            VALUE "FileVersion", "{version}"
            VALUE "InternalName", "{program}"
            VALUE "LegalCopyright", "Based on PDF4QT, (c) 2018-2026 Jakub Melka and Contributors, MIT License"
            VALUE "OriginalFilename", "{program}.exe"
            VALUE "ProductName", "Kunch PDF"
            VALUE "ProductVersion", "{version}"
        END
    END
    BLOCK "VarFileInfo"
    BEGIN
        VALUE "Translation", 0x409, 1200
    END
END
"""


def write_version_resources():
    cmake = (ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
    version = re.search(r"set\(PDF4QT_VERSION ([0-9.]+)\)", cmake).group(1)
    parts = (version.split(".") + ["0"] * 4)[:4]
    for program, name in RC_PROGRAMS.items():
        text = RC_TEMPLATE.format(commas=",".join(parts), name=name, version=version, program=program)
        path = ROOT / program / "icon.rc"
        if path.read_bytes() != text.replace("\n", "\r\n").encode("ascii"):
            path.write_bytes(text.replace("\n", "\r\n").encode("ascii"))
            print("version resource", program, name, version)


UPSTREAM_UPGRADE_CODE = "26336d8a-b2e7-44fc-9a73-68aa99900c7a"
UPSTREAM_OCR_NAMESPACE = "3C6B0F0E-6E2A-4B7B-9C2D-5E4F8A1D7B21"
GUID_RE = re.compile(r"\{([0-9A-Fa-f]{8}-[0-9A-Fa-f]{4}-[0-9A-Fa-f]{4}-[0-9A-Fa-f]{4}-[0-9A-Fa-f]{12})\}")


def new_guid(old):
    return str(uuid.uuid5(NS, old.upper())).upper()


def main():
    problems = []
    for name, edits in EDITS.items():
        path = ROOT / name
        data = path.read_bytes().decode("utf-8")
        before = data
        for old, new in edits:
            if old in data:
                data = data.replace(old, new)
            elif new not in data:
                problems.append(f"{name}: text not found: {old[:70]}")
        if data != before:
            path.write_bytes(data.encode("utf-8"))
            print("renamed in", name)

    # Own installer identity: a new upgrade code and new component GUIDs, so Kunch PDF
    # never upgrades, replaces or shares components with an installed PDF4QT.
    wxs = ROOT / "WixInstaller/Product.wxs.in"
    data = wxs.read_bytes().decode("utf-8")
    if UPSTREAM_UPGRADE_CODE in data:
        data = data.replace(UPSTREAM_UPGRADE_CODE, str(uuid.uuid5(NS, "UpgradeCode")))
        data, count = GUID_RE.subn(lambda m: "{" + new_guid(m.group(1)) + "}", data)
        wxs.write_bytes(data.encode("utf-8"))
        print(f"installer: new upgrade code and {count} component GUIDs")
    wix_cmake = ROOT / "WixInstaller/CMakeLists.txt"
    data = wix_cmake.read_bytes().decode("utf-8")
    if UPSTREAM_OCR_NAMESPACE in data:
        wix_cmake.write_bytes(data.replace(UPSTREAM_OCR_NAMESPACE, new_guid(UPSTREAM_OCR_NAMESPACE)).encode("utf-8"))
        print("installer: new GUID namespace of the OCR components")

    write_version_resources()

    if problems:
        print("\n".join(problems))
        sys.exit(1)


if __name__ == "__main__":
    main()
