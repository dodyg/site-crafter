# Site Crafter

A desktop-first static site editor built with [Blood](https://github.com/anomalyco/blood) around the [Bouze](https://github.com/sebastienros/bouze) static site generator. The first delivery target is native Windows ARM64.

## Project documents

- [Product requirements](docs/requirements.md)
- [Editor control plan](docs/editor-control-plan.md)

## Repository layout

```text
workspace.blood          Blood workspace (packages/*, apps/*)
packages/editor/         sitecrafter.editor: pure Blood editor core
packages/editor.ui/      sitecrafter.editor.ui: Source view baseline
packages/serum_ui/       serum: adapted SerumUI desktop components
packages/app/            sitecrafter.app: host sessions, preview runtime, watcher, diagnostics
apps/desktop/            sitecrafter.desktop: preview shell host loop
apps/spike/              sitecrafter.spike: M0 Windows ARM64 platform spike
```

## Workspace controls

The start screen opens an existing site or creates one from a starter. Click the site name at the top left to switch sites later.

The sidebar lists the site pages above the files. They open beside the sidebar, and edits you have not saved are still there when you come back:

- **Media** shows the images and files in the site. Select one to see its size and insert it into the open page, or import a new one.
- **Build workflow** lists the steps Bouze runs, adds steps and recipes, and shows each change as a diff before writing it.
- **Site settings** edits the site and Markdown settings. For a site made from a Site Crafter template, **Name and look** and **Navigation** edit the site's title, colors and menu. Its **Runtime** section chooses the Bouze program and workflow file for this computer only.

**History** in the page toolbar compares earlier saves of the open file with the editor and restores them. **Page** beside it renames, moves, duplicates or deletes the file. In a narrow window History is in the **Page** menu.

**New page** creates a page. **By type** groups the files by kind and **Folders** returns to the folder tree. The menu button at the top left hides and shows the sidebar.

Press **Ctrl+P** to search files and commands. Use the arrow keys to select a result, **Enter** to open it, or **Esc** to dismiss the palette. **Ctrl+Q** quits the app. The [SerumUI package](packages/serum_ui/README.md) also supplies the diff viewer, status indicators, tables and progress steps.

**Appearance**, in the sidebar, changes how the app looks on this computer; it never touches the site. Pick one of eight themes, each with a light and a dark side, or let the mode follow Windows. The app, your page text and code each have their own font and size. The first button in the Source toolbar hides or shows the document outline. These choices are kept in `preferences.json` in the app data folder.

In the Source editor, **Enter** continues Markdown lists and carries indentation, brackets and quotes auto-pair, **Tab**/**Shift+Tab** indent and outdent lines, **Ctrl+D** duplicates the current or selected lines, **Alt+Up**/**Alt+Down** move them, and **Ctrl+L** toggles a task checkbox. **Heading**, **List** and **Quote** in the toolbar work on whole lines and switch off again when pressed again. **Insert** opens the less common Markdown blocks, and any toolbar command that does not fit. **Split** shows the page beside its Markdown source; both scroll together, and clicking the page goes to that part of the source. The bottom bar shows the line, column and word count. **Outline** lists the parts of the file as a tree and marks the one you are in. Click a part to go to it, or its arrow to close it. **Ctrl+Space** suggests front-matter keys, layouts, includes and data names at the cursor; use the arrow keys and **Enter** to insert one. Site Crafter also restores each project's open tabs, active tab, cursor, mode, and sidebar state.

YAML files and the settings block at the top of a page get their own help: indentation guides, **Enter** that indents under a name and lines up list items, **Backspace** that takes back one step, and notes beside likely mistakes such as a repeated name or a missing colon. The same mistakes are listed under **Checks**. In `bouze.yml`, **Ctrl+Space** suggests names and their values. **Ctrl+/** turns lines into comments and back.

Three buttons in the page toolbar open a panel beside the editor, or over it in a narrow window:

- **Page details** edits the page's title, layout, tags and other front matter. **Apply** writes them to the open file, and **Save** applies them first. Below the fields, **Where values come from** shows the layout chain and the file that sets each value.
- **References** lists the layouts, includes, data, links and images the file uses, and opens them. Missing and dynamic targets are labelled instead of guessed.
- **Checks** lists possible problems, with their number on the button, and jumps to each one. **Why is this page missing?** explains why a page is not in the preview.

**Sections** appears on pages built from template sections, such as the landing page. It edits, adds, removes and reorders them. Unsaved changes in Page details, Sections and Site settings are kept while you work elsewhere in the app. Quitting, closing the window or switching sites lists anything unsaved and asks first. Unsaved text can be recovered when you open the site again; the other changes are lost.

**Open preview** shows the site in your browser. Click the preview status beside it to choose Mobile, Tablet, Desktop or Wide, include drafts, or set a build date. The preview resizes in place without rebuilding the site. Scroll the browser window to inspect a preset larger than your screen.

## Development

Requires [Blood 0.0.26](https://github.com/anomalyco/blood/releases/tag/v0.0.26), Clang 16 or newer, and the Windows 10/11 SDK. See `AGENTS.md` for the Blood workflow.

### Fetch packages on Windows ARM64

Git for Windows 2.50.1 rejects Blood's `GIT_CONFIG_GLOBAL=NUL` with `fatal: unable to access 'NUL': Invalid argument`. To keep your existing Git installation, download `MinGit-2.56.1.2-arm64.zip` from [Git for Windows 2.56.1.windows.2](https://github.com/git-for-windows/git/releases/tag/v2.56.1.windows.2) and extract it to `%LOCALAPPDATA%\Programs\MinGit`.

Run these commands from the workspace root in PowerShell. The override applies only to Blood in this session.

```powershell
$env:BLOOD_GIT = Join-Path $env:LOCALAPPDATA 'Programs\MinGit\cmd\git.exe'
& $env:BLOOD_GIT --version  # git version 2.56.1.windows.2
blood pkg fetch
blood pkg fetch --frozen
```

`blood pkg fetch` downloads the versions in `package.lock`. The frozen check verifies the cache offline. Use `blood pkg update` only when intentionally refreshing the lockfile.

### Build on Windows ARM64 with Clang

Blood 0.0.26 appends `-fno-gnu-inline-asm` to C sources in fetched packages such as `ui`. On Windows ARM64, `<windows.h>` includes Clang's `<intrin.h>`, whose `__nop()` uses `__asm__` under `__aarch64__` in every Clang 16–23 release checked, so `blood test` and `blood build` fail in `pkg/ui/win/d3d12_win.c` with `GNU-style inline assembly is disabled` ([anomalyco/blood#214](https://github.com/anomalyco/blood/issues/214)). Until Blood fixes this upstream, build the repository's `BLOOD_CC` wrapper and use it for the session:

```powershell
New-Item -ItemType Directory -Force .build | Out-Null
$clang = (Get-Command clang.exe -ErrorAction SilentlyContinue).Source
if (-not $clang) { $clang = Join-Path $env:ProgramFiles 'LLVM\bin\clang.exe' }
& $clang -O2 tools/blood-clang/clang-noasm.c -o .build/clang-noasm.exe
$env:BLOOD_CC = (Resolve-Path .build/clang-noasm.exe).Path
```

The wrapper replaces `-fno-gnu-inline-asm` with `-fgnu-inline-asm` and runs the real `clang.exe` found on `PATH` or in `%ProgramFiles%\LLVM\bin`; set `BLOOD_REAL_CC` if Clang is installed elsewhere.

### Test and build

```powershell
blood test
blood check
blood lint
blood build sitecrafter.spike.main --target windows-arm64 -o .build/spike.exe
blood build sitecrafter.desktop.main --target windows-arm64 -o .build/desktop.exe
```

Blood's Windows ARM64 target and native UI backend are experimental; the project treats the M0 spike as the gate before building the application and editor UI on top of them.
