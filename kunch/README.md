# Kunch PDF

Kunch PDF is a fork of [PDF4QT](https://github.com/JakubMelka/PDF4QT) by Jakub Melka and Contributors,
used under the MIT License (see `LICENSE`). The fork renames the programs and the Windows installer,
and has its own icons. The PDF engine and every feature come from PDF4QT unchanged.

| Program | Upstream name | .exe file |
| --- | --- | --- |
| Kunch PDF (view, edit, annotate, forms, sign, encrypt, compress, OCR) | PDF4QT Editor | Pdf4QtEditor.exe |
| Kunch PDF Viewer | PDF4QT Viewer | Pdf4QtViewer.exe |
| Kunch PDF PageMaster (merge, split, reorder pages) | PDF4QT PageMaster | Pdf4QtPageMaster.exe |
| Kunch PDF Diff (compare two PDFs) | PDF4QT Diff | Pdf4QtDiff.exe |

The .exe, library and file-format names stay as upstream has them, so new PDF4QT releases merge cleanly.

## Taking a new PDF4QT release

```
git fetch upstream
git merge upstream/master
python kunch/rebrand.py      # renames anything new; safe to run twice
python kunch/make_icons.py   # only if upstream changed the icons
git push
gh workflow run WindowsInstall.yml --repo Archiwares/KunchPDF
```

The Windows installer is built by the `Windows_MSI` workflow (GitHub Actions, run by hand). Its file is
still called `JakubMelka.PDF4QT_<version>.msi`, because the workflow file is upstream's; the program it
installs is Kunch PDF, in its own folder, with its own upgrade code.
