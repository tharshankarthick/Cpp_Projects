# ForenSight

**Every Byte Tells a Story.**

ForenSight is a desktop digital forensics investigation toolkit built with **C++17**, **Qt 6 (Widgets, SQL, Concurrent, Test)**, **SQLite**, and **CMake**.

![ForenSight Dashboard](docs/dashboard.png)

## Implemented Modules

1. **Dashboard** — Live SQLite KPI cards (cases, evidence items, analyses, integrity checks), custom-painted Evidence Integrity donut chart, status breakdown bars, quick actions, Recent Cases, and Recent Investigation Activity.
2. **Case Management** — Auto-generated unique case IDs (`FS-YYYY-NNNN`), create/edit dialog with validation (`CaseDialog`), descriptions, open/close workflow, search & status filtering, and safeguarded deletion (`DELETE` confirmation) that removes working copies while leaving originals untouched.
3. **Evidence Manager** — Single file and recursive folder import, verified read-only working copies (original SHA-256 == copy SHA-256), MIME detection, search & integrity filtering, and a selected-evidence detail panel.
4. **Metadata Analyzer** — Structured tabbed panels for General & Magic Signature verification (20+ binary file signatures), Extension-vs-Signature mismatch detection, clearly separated Filesystem vs Embedded EXIF timestamps, JPEG/TIFF EXIF tag extraction, anomalies/warnings, and a 4 KB raw hex preview.
5. **Hash & Integrity** — Standalone SHA-256 generator, side-by-side file-to-file comparison, working-copy integrity verification, case SHA-256 manifest export, and searchable verification history.
6. **Hex Viewer** — Read-only buffered hex/ASCII inspector (4 KB paging), ASCII and hexadecimal pattern search across chunks, jump-to-offset navigation, and external file open support.
7. **Investigation Timeline** — Chronological application-recorded audit log with category and text filtering, clearly distinguished from extracted filesystem/EXIF timestamps.
8. **Reports** — Formatted CSV export (formula-injection safe), styled A4 PDF investigation report (`QPdfWriter`), SHA-256 manifest export, and persisted report history in SQLite.
9. **Settings** — Default investigator name persistence (`QSettings`), working-copy workspace path display, and forensic handling notice.

## Build & Test (Windows / MinGW)

```powershell
cmake -S . -B build/Desktop_Qt_6_12_1_MinGW_64_bit_Debug
cmake --build build/Desktop_Qt_6_12_1_MinGW_64_bit_Debug -j 8
ctest --test-dir build/Desktop_Qt_6_12_1_MinGW_64_bit_Debug --output-on-failure
```

Verified with **Qt 6.12.1 MinGW 64-bit** on Windows:
- `tests_core` (SHA-256 NIST vectors, empty file, missing file, cross-chunk search, magic signature mismatch detection, EXIF reader, CSV formula-injection safety, SQLite CRUD & foreign keys) — **PASSED**
- `tests_ui` (all 9 navigation pages, evidence selection, metadata analysis, hash verification, CSV/PDF/manifest export, hex search, safeguarded case deletion) — **PASSED**

## Forensic Scope & Limitations

- Educational and portfolio digital forensics toolkit — not a certified courtroom tool.
- Does not perform physical disk imaging or deleted-file recovery.
- A matching SHA-256 hash verifies byte-level consistency between files, but does not by itself establish authenticity or legal chain of custody.
- Original evidence files are never modified; ForenSight operates on read-only working copies.
