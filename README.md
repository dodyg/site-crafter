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

Use **Tree** in the content browser to browse folders and **Groups** to return to the grouped list. **Hide files** collapses the sidebar. **Files** brings it back.

Press **Ctrl+P** to search files and commands. Use the arrow keys to select a result, **Enter** to open it, or **Esc** to dismiss the palette. The [SerumUI package](packages/serum_ui/README.md) also supplies the diff viewer, status indicators, tables and progress steps.

Open the URL shown in the preview card in a browser. Use **<** and **>** in the desktop app to switch between Mobile, Tablet, Desktop and Wide. The preview resizes in place without rebuilding the site. Scroll the browser window to inspect a preset larger than your screen.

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

### Test and build

```powershell
blood test
blood check
blood lint
blood build sitecrafter.spike.main --target windows-arm64 -o .build/spike.exe
blood build sitecrafter.desktop.main --target windows-arm64 -o .build/desktop.exe
```

Blood's Windows ARM64 target and native UI backend are experimental; the project treats the M0 spike as the gate before building the application and editor UI on top of them.
