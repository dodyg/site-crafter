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
packages/app/            sitecrafter.app: host sessions, preview runtime, watcher, diagnostics
apps/desktop/            sitecrafter.desktop: preview shell host loop
apps/spike/              sitecrafter.spike: M0 Windows ARM64 platform spike
```

## Development

Requires Blood 0.0.25, Clang 16 or newer, and the Windows 10/11 SDK. See `AGENTS.md` for the Blood workflow.

```powershell
blood test
blood check
blood build sitecrafter.spike.main --target windows-arm64 -o .build/spike.exe
blood build sitecrafter.desktop.main --target windows-arm64 -o .build/desktop.exe
```

Blood's Windows ARM64 target and native UI backend are experimental; the project treats the M0 spike as the gate before building the application and editor UI on top of them.
