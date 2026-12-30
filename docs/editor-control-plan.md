# Site Crafter — Editor Control Plan

| Field | Value |
| --- | --- |
| Status | Draft for review |
| Version | 1.2 |
| Date | 2026-12-29 |
| Scope | Blood-native text editor control for Site Crafter |
| First platform | Windows ARM64 |
| Related requirements | AUT-04, AUT-05, AUT-08, BLD-01, NFR-01, NFR-02, NFR-04 |

This plan defines the editor control without using FullBleed as a dependency, code source, or required compatibility target. The control is built from Blood packages and Site Crafter's own requirements. FullBleed's interaction ideas may be compared informally, but no FullBleed module, macOS bridge, parser, or license obligation is part of this plan.

## 1. Goal and boundaries

Build a reusable Blood editor control for Site Crafter that supports:

- Source editing for every supported text file;
- Markdown authoring with Source and Visual modes;
- Bouze-specific Markdown extensions and protected Liquid/HTML regions;
- Syntax highlighting, find/replace, folding, and outline navigation where supported;
- Lossless source-span edits with explicit save/host ownership;
- Windows ARM64 first, with a portable core suitable for later macOS/Linux targets.

The control does **not** own:

- Project/site configuration, page creation, tabs, or file dialogs;
- Filesystem writes, external-edit conflict detection, or project history;
- Bouze invocation, preview HTTP serving, or WebView2/browser hosting;
- Markdown-to-HTML rendering used for final output;
- Structured theme sections (AUT-08), which live in a separate template/section form layer;
- Evaluation of Liquid, CSS, JavaScript, or HTML templates.

The Bouze build is always the output authority. The editor only edits and presents source.

## 2. Platform and language context

- Main implementation language: **Blood**, pinned to a known version in the workspace/package lock. Blood is pre-alpha with no backward-compatibility guarantee.
- Target: **Windows ARM64 first**, using Blood `pkg/ui` (Win32, Direct3D 12, DirectWrite) and Blood text/document packages.
- Blood `windows-arm64` and the Windows UI backend are experimental and not covered by the same CI/runtime validation as the documented platforms. A platform spike is the first milestone.
- The control core is pure Blood with no UI or FFI dependency; platform-specific behavior belongs only to the `pkg/ui` view layer.
- Bouze's published Windows binary is x64 today. The Bouze runtime strategy (emulated x64 or a validated native Windows ARM64 build) is a separate platform dependency for preview/build work.

## 3. Package architecture

```text
sitecrafter.editor        # pure Blood core, no UI or FFI
  model                     UTF-8 spans, blocks, inlines, protected ranges
  language                  language registry and line-lexer contracts
  parse_md                  pkg/md.EventStream + Bouze extension layer
  lexers                    HTML, CSS, Liquid, XML, CSV/TSV, plain-text adapters
  ops                       source-preserving edit operations
  selection                 source spans ↔ display runs, line/column helpers
  tests

sitecrafter.editor.ui     # Blood pkg/ui views and messages
  source_view
  visual_view
  text_surface              rich layout, paint, hit testing, selection, IME
  commands                  slash menu, toolbar, find bar, outline
  tests                     ui.FakeShell / headless tests

sitecrafter.app           # host integration
  open/save, document tabs, preview debounce, diagnostics mapping
```

Dependencies are Blood packages only: `ui`, `ui.app`, `ui.tokens`, `ui.doc`, `md`, `syntax` where useful, and small pure parsers such as `yaml`/`toml` for metadata validation. No JavaScript runtime is introduced into the product.

## 4. Core document model

- Every document is UTF-8 text in a `ui.doc.Document` / `ui.SharedDocument`. Byte offsets are the common currency between the editor, lexers, and host.
- Every parsed block, inline, and protected range carries a half-open source span `{ start, end }`.
- A line index maps byte offsets to line/column positions for selection, diagnostics, and language lexers. All edit boundaries use `ui.doc` grapheme boundaries so Unicode and emoji cannot be split.
- Front matter is detected before Markdown parsing:
  - YAML between `---` lines;
  - TOML between `+++` lines;
  - stored as a distinct region and preserved verbatim.
- The Markdown layer uses Blood `pkg/md` `EventStream` as its CommonMark/GFM base because it provides block and inline events with source spans.
- A Bouze extension layer adds:
  - Liquid tags (`{{ }}`, `{% %}`), including whitespace-trim forms and `{% raw %}`;
  - GitHub alerts and `:::note` / `::::tabs` containers;
  - footnotes and definitions;
  - Mermaid, Graphviz, and chart fences as typed code blocks with their raw info strings;
  - unknown, unmatched, or structurally ambiguous syntax as protected source blocks.
- Liquid inside Markdown is protected first and never rewritten as Markdown. Liquid inside fenced code follows Bouze's default fence protection. If a page contains structural Liquid control flow that cannot be represented safely, that block falls back to Source editing.
- The Markdown parser produces an **editing model**, not HTML. Output parity is verified through the real Bouze build and preview.

## 5. Language support plan

All text files use one document/editor control and one language registry. Markdown is the only language with a rich Visual mode; every other language is Source-only.

### 5.1 File-type matrix

| File type | Extensions / examples | Mode | Highlighter behavior |
| --- | --- | --- | --- |
| Markdown | `.md`, `.markdown`, `.mdown`, `.mkd` | Source + Visual | `pkg/md` structure, front matter, Bouze extensions, protected Liquid/HTML; optional code-fence delegation |
| HTML template | `.html`, `.htm`, includes/layouts | Source only | HTML lexer; embedded `<style>` delegates to CSS; `<script>` delegates to JavaScript; Liquid overlay where evaluated |
| Liquid template | `.liquid`, `.html.liquid`, `.xml.liquid`, `.json.liquid`, `.txt.liquid` | Source only | Base language from the extension before `.liquid`; bare `.liquid` defaults to HTML; Liquid overlay |
| CSS | `.css` | Source only | CSS lexer: comments, strings, selectors, at-rules, properties, values, units, nesting, embedded Liquid if the workflow evaluates it |
| JavaScript | `.js`, `.mjs` | Source only | Blood `pkg/syntax` JavaScript lexer |
| YAML / TOML | `.yml`, `.yaml`, `.toml`, `bouze.yml`, `douze.yml` | Source only | Blood `pkg/syntax` YAML/TOML lexer; known-schema forms live in the app layer |
| JSON | `.json` | Source only | Blood `pkg/syntax` JSON lexer |
| XML / feed templates | `.xml`, `.rss`, `.atom`, `.xml.liquid` | Source only | XML lexer plus Liquid overlay; no visual DOM |
| CSV / TSV | `.csv`, `.tsv` | Source only | Plain or CSV/TSV tokenizer; the Form view edits rows, not the editor itself |
| Plain text | `.txt`, `robots.txt`, unknown text files | Source only | Plain text; exact-byte preservation |
| Binary files | Images, fonts, archives, etc. | Not opened as text | Host delegates to media viewer or OS |

### 5.2 Language registry and `LanguageSpec`

The host selects a language from the filename, extension, and known project roles. The registry entry carries:

- language identifier and list of matched extensions/names;
- lexer provider and line state type;
- line-comment and block-comment tokens;
- bracket pairs and auto-indent rules;
- fold-range provider;
- whether Liquid overlay applies;
- whether the language supports Markdown Visual mode (only Markdown);
- optional snippet set.

Unknown text extensions open as plain text unless the user explicitly selects another language for that document. Language selection never changes file contents.

### 5.3 Highlighter contract

Lexers are pure Blood, line-oriented, and incremental:

```text
LanguageSpec {
    id, matches, comment_tokens, brackets, fold_rules,
    liquid_overlay, visual_mode, lexer
}

Token { start, end, style }          // UTF-8 byte offsets within the document
LexState                              // carried from one line to the next
tokenize_line(spec, line, state) -> (tokens, next_state)
```

- Only visible and recently edited lines are tokenized on demand; state is cached by document revision and line.
- Style names are semantic (keyword, string, comment, tag, attribute, number, selector, property, operator, invalid, etc.) and map to the active UI theme through `ui.tokens` / `ui.Style`.
- Lexers never reformat text, insert markup, or alter line endings.

### 5.4 Composite languages

- **HTML + Liquid:** the lexer recognizes HTML comments, tags, attributes, and raw-text blocks. Inside `<style>` it hands off to CSS; inside `<script>` it hands off to JavaScript. Liquid spans are detected at the HTML layer and highlighted with higher priority than HTML text.
- **Liquid + base:** the host resolves the base language first (for example `.xml.liquid` → XML), then overlays Liquid tokenization. Liquid is enabled for file types that Bouze evaluates as templates (including Markdown, HTML, Liquid, JSON, XML, and text templates) and for layouts evaluated by the layout step.
- **Markdown + extensions:** Markdown handles its block/inline grammar; Liquid and raw HTML remain protected ranges; fenced blocks with known languages may delegate syntax coloring to the corresponding lexer while preserving the raw fence text.
- **CSS/JS + Liquid:** Liquid overlay is enabled only when the active workflow evaluates that file type; otherwise the file is highlighted as plain CSS/JS.

### 5.5 Lexer coverage and strategy

Blood `pkg/syntax` currently covers Blood, Rust, Swift, Kotlin, TypeScript/JS, Python, Shell, JSON, C, SQL, YAML/TOML, Diff, and plain text. It does not cover HTML, CSS, Liquid, XML, or CSV/TSV.

The initial site-authoring set therefore adds local pure-Blood lexers for:

1. **HTML:** comments, tags, attributes, quoted/unquoted values, entities, script/style regions, Liquid spans.
2. **CSS:** comments, strings, at-rules, selectors, declarations, values, functions, numbers/units, custom properties, nesting.
3. **Liquid:** output tags, tag blocks, whitespace-trim delimiters, tag names, filters, strings, numbers, operators, comments/raw blocks.
4. **XML and CSV/TSV:** lightweight lexical support for template/data files; plain fallback is acceptable initially.

For broader future language coverage, evaluate sharing or extracting Bouze's pure-Blood TextMate highlighting pipeline. Do not import FullBleed's Apple-only grammar loader or its C compression bridge.

### 5.6 Editing behavior by language

- Markdown gets toolbar formatting, slash commands, visual mode, table/task/fence helpers, and protected-region handling.
- HTML, CSS, Liquid, JavaScript, XML, and data files get Source editing only: syntax highlighting, find/replace, comment toggle, bracket matching, auto-indent, and fold ranges. They do not get Markdown Visual mode or DOM editing.
- Liquid expressions, template tags, CSS calculations, and JavaScript are never evaluated in the editor. Bouze builds and the preview are the authority.
- HTML/Liquid layout and template edits are saved as source; the host triggers a site rebuild and updates the preview.
- HTML pages can be opened in Source mode and previewed like Markdown pages. CSS/JS edits trigger the same preview rebuild without a page-local Visual view.
- CSV/TSV and XML open in text Source mode in the editor MVP; the Form view edits their rows, outside this control.
- Diagnostics: Bouze build errors are mapped back to file and line/byte span by the host when possible. Lightweight bracket/tag imbalance checks may appear as advisory markers, but full language servers and validators are not part of the editor MVP.

### 5.7 Rendering, find/replace, and navigation

- Syntax-highlighted text uses the interactive Source surface: model-measured wrapped geometry, lexer runs painted with `View.paint_text`, and selection/caret rectangles painted over a transparent native `SharedDocument` field. The native field remains the input, IME, clipboard, and accessibility path until Blood exposes accessible rich text ranges.
- Find/replace is language-independent and operates on the shared document with case-sensitive and regex options. Replacement preserves surrounding bytes.
- Outline/fold support is language-specific:
  - Markdown: headings, front matter, fenced blocks;
  - HTML/XML: element nesting;
  - CSS: rule blocks;
  - Liquid: tag blocks;
  - JSON/YAML/TOML: indentation or delimiter regions.
- Comment toggling uses each `LanguageSpec`'s comment tokens and never applies Markdown rules to HTML/CSS/Liquid or vice versa.

## 6. Editing model and modes

### 6.1 Source mode

- Initial implementation uses `ui.SharedDocument` + `ui.View.editor` for reliable focus, selection, clipboard, undo/redo, and IME.
- Toolbar and slash commands operate on UTF-8 byte spans through revision-checked `ui.doc` edits.
- Find/replace, file reload, external-edit conflict detection, and atomic saving are owned by the host or shared document session.
- Syntax-highlighted Source mode paints an interactive `TextSurface`-style projection while keeping the native `SharedDocument` field mounted for input, IME, and accessibility; pointer hit testing and preedit placement use the same grapheme-aware surface geometry.

### 6.2 Visual mode (Markdown only)

1. **Block-level Visual mode first:** render front matter, headings, paragraphs, lists, tasks, callouts, code fences, tables, and protected source cards as Blood `ui` blocks. Clicking a block edits its canonical source span. Tables/tasks use dedicated controls that emit exact source edits.
2. **Inline rich Visual mode (gated):** if `TextSurface` passes the spike, hide safe Markdown markers, map display runs to source spans, and support inline editing/style changes. Liquid, raw HTML, complex tables, and unsupported constructs remain protected source cards.
3. If the rich surface cannot meet IME, selection, and accessibility requirements on Blood `pkg/ui`, keep Visual mode block-level and Source-editable rather than shipping an unreliable inline editor.

### 6.3 Source-preserving edit operations

- Insert/replace/delete at byte spans; wrap/unwrap emphasis, strong, strike, highlight, inline code, and links.
- List/task continuation, fence entry/exit, table-cell return, explicit table formatting, callout/container insertion, and slash-command block insertion.
- All commands group their splices as one undo transaction.
- No command reflows unrelated lines, rewrites Liquid, changes fences, or normalizes untouched front matter.

### 6.4 Host contract

The editor exposes messages such as `Open`, `Changed { revision }`, `SaveRequested`, `ExternalReload`, `PreviewResult`, and `SelectDiagnostic`. The host owns files, tabs, saving, rebuild debouncing, preview serving, and diagnostics. A stale revision cannot apply an edit; an external file change reloads only inside a revision-checked session.

## 7. Rich text surface (TextSurface)

`TextSurface` is the high-risk shared UI primitive for styled runs, syntax highlighting, selection, caret placement, and inline Visual mode.

Inputs: a `ui.doc`/shared document, a display model of styled runs with source spans, theme, and viewport.

Responsibilities to validate in the spike:

- layout through `ui.tokens.RichDoc` / `RichLayout` and painting through `View.paint_text`/canvas primitives;
- hit testing between pointer/selection and source byte spans;
- caret, selection, copy/cut/paste, scrolling, and cursor visibility;
- keyboard and IME composition through public Blood UI/document APIs;
- accessibility exposure for screen readers and keyboard focus;
- performance on large documents and incremental relayout.

If public `pkg/ui` APIs cannot support IME and accessibility cleanly, stop and decide whether to extend `pkg/ui` upstream or limit visual/highlighted modes. Do not build a custom IME stack in application code.

## 8. Windows ARM64 platform gate

M0 must run on native Windows ARM64 hardware before the editor UI is committed:

1. Build and run a minimal `pkg/ui` app with `--target windows-arm64`.
2. Verify `ui.SharedDocument`/`v.editor`, DirectWrite text measurement, D3D12 rendering, keyboard, clipboard, undo, and IME.
3. Verify `View.paint_text` + `ui.tokens.RichLayout` rendering, selection painting, and hit testing.
4. Verify compile/run of the pure-Blood lexer package headlessly.
5. Record go/no-go and any required upstream Blood fixes.

Known platform constraints: Blood `windows-arm64` is experimental/cross-compile only in current docs, Windows `pkg/ui` is experimental, and the installed Blood compiler is an x64 binary running under emulation on Windows ARM64. The Bouze runtime for preview/build also needs an explicit x64-emulation or validated native ARM64 decision.

### 8.1 M0 execution log (2026-12-28)

- **Environment:** Windows ARM64 host, Blood 0.0.25 (x64 compiler under Windows emulation), Clang 23.1.7, Windows SDK 10.0.26100, Git for Windows 2.50.1.
- **Spike:** `apps/spike` (`sitecrafter.spike`) opens a native window, renders a `ui.SharedDocument` editor with a sample Markdown document, and paints a `View.paint_text` banner. The pure `ui.tokens.RichDoc`/`RichLayout` test passes.
- **Build:** `blood build sitecrafter.spike.main --target windows-arm64 -o .build/spike.exe` produced an ARM64 PE executable that launches and renders on this host.
- **Platform findings:**
  - Blood 0.0.25 and 0.0.26 set `GIT_CONFIG_GLOBAL=NUL` during package fetching, which Git for Windows 2.50.1 rejects. The spike used a local wrapper. With Blood 0.0.26, use [ARM64 MinGit 2.56.1.windows.2](../README.md#fetch-packages-on-windows-arm64) directly through `BLOOD_GIT`.
  - Blood passes `-fno-gnu-inline-asm` to external-package C sources. Clang's ARM64 `intrin.h` uses GNU inline assembly (`__nop()` under `__aarch64__`), so the `ui` Windows C host needs a `BLOOD_CC` wrapper that restores `-fgnu-inline-asm`; use the repository wrapper documented in [README](../README.md#build-on-windows-arm64-with-clang) until [anomalyco/blood#214](https://github.com/anomalyco/blood/issues/214) is fixed upstream.
  - `ui.SharedDocument` has no public text or revision accessors outside the `ui` package. The host cannot yet read edited text for saving/preview without an upstream API or an application-owned document projection.
  - Interactive rich-surface behavior (IME, selection, hit testing, accessibility, scrolling) is not yet verified; the M0 rendering gate is only partially passed.

### 8.2 M1 execution log (2026-12-28)

- **Scope:** Pure-Blood `sitecrafter.editor` package with no UI or FFI dependency; added `md` and `syntax` Blood package dependencies only.
- **Model and parser:** UTF-8 spans/line index, front matter detection, layered protected ranges, `pkg/md.EventStream` GFM block model, source-span inline scanner, and Bouze extension scanning (alerts, containers/tabs, footnotes, typed diagram/chart/math fences, protected unsupported syntax).
- **Languages and highlighting:** Liquid, CSS, HTML, XML lexers; `pkg/syntax` bridge for JS/YAML/TOML/JSON and HTML `<script>`; language specs with comment, bracket, fold, visual-mode, and Liquid overlay metadata; line-oriented lexers and revision-cached lazy line-state highlighting.
- **Editing:** Revision-checked UTF-8-safe edit transactions, inline wrap/unwrap/toggles, comments, list/task continuation, block/container/alert insertion, fence toggle, table cell/row commands, and table formatting preserving line endings and untouched bytes.
- **Verification:** `blood check` passes, `blood lint` reports 0 findings, and `blood test` passes 89 tests. A workspace `blood-lint.json` allows `large_copy_struct` for explicit per-line syntax state snapshots.
- **Next gate:** M2 source mode and the remaining M0 rich-surface/IME/accessibility validation on Windows ARM64.

### 8.3 M2 progress log (2026-12-28)

- **Editor services:** Added regex-backed find/replace, source-span outline and fold data for all supported languages, and a language/mode-aware toolbar command catalog.
- **Host services:** Added `sitecrafter.app` tab sessions, revision-checked edits, atomic save, external-change reload/conflict handling, host messages, single-flight preview tracking, Bouze preview/production argument builders, and best-effort build diagnostic parsing/mapping with raw-log fallback.
- **UI baseline:** Added `sitecrafter.editor.ui` with a headless-tested `v.editor` Source view, language-aware toolbar buttons, and outline pane.
- **Host execution and recovery:** Added the Bouze preview/production process runner with captured output and diagnostics parsing, a lossless recovery codec with atomic recovery-file persistence, and session-backed dispatch for language-aware toolbar edits, comment toggles, links, fences, tables, containers, and alerts.
- **Preview HTTP serving core:** Added clean-URL/index/trailing-slash/custom-404/subpath request resolution, MIME mapping, HTML-only polling reload injection with a generation endpoint, file-backed response handling, and HTTP/1.1 HEAD-safe wire serialization. Preview reload generations follow the last successful published build, so failures keep serving the previous preview.
- **Loopback adapter and watcher coordination:** Added a loopback-only (`127.0.0.1`) preview listener with a shared published-snapshot store, request-head parsing, per-connection HTTP serving, and graceful close; verified with a real loopback exchange test. Added preview watch rules for source inputs, active workflow/config, and exclusions for generated output, staging, VCS, dependencies, and app state, plus a 300 ms debounce coordinator feeding the single-flight tracker while preserving the last-good reload generation across failures.
- **Host preview runtime loop:** Added `PreviewRuntime` in `preview_runtime.blood` wiring the listener, poller, snapshot store, watcher, and debounce tracker into the host loop. The host calls `request_initial_build` on project open, then `pump` from its event loop to poll watched files, serve ready loopback requests, and receive the next due build generation; after running Bouze off the UI thread it calls `finish_build`, which rescans that generation's fresh isolated staging directory and publishes the snapshot only on success. Failed builds leave the previous snapshot and reload generation untouched. `tick` and `tick_with_process` provide convenient loop steps, and loopback tests cover initial 404, clean URLs, redirects, stale-generation cleanup, failed-build preservation, recovery, reload generation, and stage file scanning.
- **OS file watcher backend:** Added `PreviewFileWatcher` in `preview_watcher.blood`, polling `std.sys.Fs` so it works on Windows ARM64 and under `MemFs` tests. The first poll records a baseline; later polls compare path, size, modified/change timestamps, and file identity to report added, changed, and deleted files. It scans the effective source root plus `bouze.yml`/`douze.yml` and the active workflow path, while `preview_should_watch` excludes generated output, staging, VCS, dependencies, and app state. `PreviewRuntime.pump` polls the watcher every 500 ms by default (configurable) and feeds changes into debounce before serving HTTP and scheduling due builds.
- **Desktop UI shell connection:** Added `apps/desktop` (`sitecrafter.desktop`) using `ui.app.Runner` with a 50 ms `Shell.every` tick. The host captures the linear `PreviewRuntime` outside Storable UI state, requests the initial build, pumps loopback requests/watcher changes on each tick, and prepares isolated build generations (`pump`/`prepare_build_job`). Bouze runs off the UI thread via `std.sys.spawn_io`; the tick polls child completion while draining stdout/stderr, then publishes successful snapshots (`complete_build`) and aborts any active child on exit. The window shows the preview URL, status, published generation, project path, and a Quit action. End-to-end Windows ARM64 smoke test: launched the shell against a demo project with a fake Bouze executable, served generation 1 over HTTP, edited the source file, observed automatic rebuild to generation 2 with updated HTTP output, and closed cleanly.
- **Source view in the desktop shell:** The shell opens an initial project file (default `_content/page.md`, overridable with `SITECRAFTER_FILE`) into `TabSession`, renders `sitecrafter.editor.ui.draw_source_editable` with the language-aware toolbar, outline, and `v.editor` baseline, and shows file/dirty/save status. Toolbar commands map `SourceMsg.Command` into the host, dispatch through `dispatch_command` using the projected selection, refresh the view, and an explicit Save or Ctrl+S writes dirty session text atomically so the preview watcher rebuilds. The toolbar wraps into readable rows for the desktop width.
- **Host-side document projection:** Added `document_input.blood` so direct editor input is applied to the app-owned `TabSession` document instead of relying on private `SharedDocument` text. It handles UTF-8-safe text insertion and selection replacement, backspace/delete, Enter with matching CRLF/LF line endings, Tab/Space, arrows, Home/End, Up/Down, pasted newline normalization, and UTF-8 IME text commits. `draw_source_editable` intercepts `View.on_input` events, measures source lines with `View.measure_text` to map left-click coordinates to a UTF-8 caret offset, and exposes `SourceInput.Caret`; the desktop places the caret, updates the `SharedDocument` selection, and refocuses the field. IME `Composing` and `Blur` events are tracked and shown in the footer, then cleared on commit. Verified on Windows ARM64: typing `XYZ` and Ctrl+S wrote `XYZ# Hello One` and rebuilt the preview; clicking at the end of `First line` and typing `!` saved `First line!`.
- **Build diagnostics in the shell:** The desktop build poll now returns the child exit code plus captured stdout/stderr instead of only an ok flag. Completed output is parsed with `parse_build_output` using the real preview command line, and the shell stores diagnostics, a summary, and a truncated raw-log fallback. The diagnostics card lists severity, path, line/column, and message; when a failure has no parseable diagnostic lines it shows the raw log excerpt. End-to-end Windows ARM64 smoke test with the failing fake Bouze: generation 1 was served, adding the failure trigger made build 2 fail with `error _content/page.md:1:1: synthetic build failure` shown in the shell while the preview kept serving generation 1.
- **Selection and inline IME preedit:** Pointer capture and left-button drag now update a UTF-8-safe selection in the projected document (clicking sets the anchor, dragging moves the caret, Shift-click extends from the existing anchor); Shift+Left/Right/Up/Down/Home/End extends by movement keys through `DocumentInput.Extend`. The source view renders active IME composition inline at the measured caret position with an accent preedit box instead of only in the footer. Verified with Windows ARM64 desktop smoke automation: dragging across `First line` and typing replaced it with `X`, then Shift+Left and typing replaced that with `Z`; the inline preedit path is covered by a headless scene render test and a temporary real-window harness screenshot.
- **Real Bouze runtime validation (Windows ARM64):** Built Bouze natively from the research clone at baseline commit `5394884` (`bouze 0.1.0`) using local Blood `0.0.25`; the temp clone lockfile was updated only outside this repository. The desktop shell now detects the project config package (explicit `SITECRAFTER_WORKFLOW`, `douze.yml`, `bouze.yml`, or inferred default) and forwards the resolved workflow as `-w <path>`. With the real executable and a custom `bouze.yml`, the shell served `/page/` from generation 1, adding invalid front matter produced the real Bouze failure parsed as `error _content/bad.md:2:1: unterminated flow collection`, kept generation 1 served, and recovered after removing the file. Editing in the shell and Ctrl+S rebuilt with the real executable and served the updated page. The diagnostic parser also handles Bouze's `stage: /path: yaml(line,col): message` and `stage: /path: line N, col M: message` formats.
- **Windows ARM64 smoke validation (2026-12-28):** Rebuilt `sitecrafter.spike.main` for `windows-arm64`, launched `.build/spike.exe` on the host, and captured the native window: title, `paint_text` banner, and `SharedDocument` editor rendered and the window closed cleanly. `sitecrafter.editor.ui` source view passes its headless render/edit test. Interactive rich-surface IME, selection, hit-testing, and accessibility behavior remain an M0/M4 gate.
- **Verification:** `blood check` passes, `blood lint` reports 0 findings, `blood test` passes 140 tests, and the Windows ARM64 spike and desktop shell builds succeed; Windows ARM64 desktop smoke tests passed against both the fake executable and the real Bouze build.
- **Next gate:** M3 Markdown Visual (block-first) and the MVP-0 vertical slice (project/runtime selection, production build/export); rich-surface IME/selection/accessibility remains an M4 gate.

### 8.4 M3 progress log (2026-12-28)

- **Block Visual model:** Added `packages/editor/visual.blood` with source-spanned Visual blocks for YAML/TOML front matter, headings, paragraphs, list items, GFM tasks, quotes, GitHub alert callouts, known Bouze containers, typed code fences with info strings, tables, rules, and protected source cards for Liquid/HTML/Bouze syntax. Blocks are sorted into a non-overlapping source order; `visual_content_text`, `visual_detail_text`, `visual_source_text`, `visual_block_at`, and the exact one-byte `visual_toggle_task` edit are covered by tests including CRLF preservation and container/alert handling.
- **Block Visual view:** Added `packages/editor.ui/visual_view.blood` rendering block cards with heading hierarchy, list/task controls, callout/container/source cards, and clickable block activation. Dedicated task buttons emit `VisualMsg.ToggleTask`, block activation emits `VisualMsg.ActivateBlock`, and Save is exposed through `VisualMsg.Save`. Headless scene tests cover rendering and pointer routing for block activation, task toggling, and the Save key binding.
- **Desktop shell integration:** Markdown files open in Visual mode by default with a Source/Visual toggle in the shell header; non-Markdown files remain Source-only. Activating a block switches to Source mode with the caret placed at the block's canonical source start. Task checkboxes toggle the source marker through the session's revision-checked edit path and mark the tab dirty; the header Save action saves the exact source change, while the Visual Save key binding is covered by the headless key-routing test. Windows ARM64 smoke against real Bouze verified the Visual view rendered front matter, heading, and task blocks, toggling the first task persisted `- [x]`, activating the heading opened Source at `# Visual Mode`, and returning to Visual after save showed the updated block with preview generation 2.
- **Table and container controls:** Visual Table blocks now parse into header/data cell spans; each cell is a dedicated button that opens Source at its exact cell content while the delimiter row stays non-editable. Format table and Add row emit exact source edits through the shared revision-checked Visual edit path. Container blocks strip the opening/closing colon fences for display, show the title and body, cycle simple aside kinds (note → tip → caution → danger) by replacing only the opener token, and open Source at the title span via Edit title. Pure model tests cover CRLF cell edits, pipe escaping/newline normalization, row insertion, table formatting, container body extraction/cycling, and Tabs rejection; headless UI tests cover all five control messages. Windows ARM64 smoke verified table rendering, Format table saving aligned source, Add row creating the empty row and marking the tab dirty, table cell activation opening Source at the cell, and container kind cycling with the updated Tip card and dirty state.
- **Parallel MVP foundation modules (2026-12-28):** Added pure, headless-tested app/editor modules without shell wiring: `packages/app/project.blood` detects `bouze.yml`/`douze.yml`/inferred/explicit workflows, parses simple top-level `site:` directory settings, normalizes project paths, and reads under `MemFs` without rewriting project files; `packages/app/runtime.blood` parses `bouze --version`, validates the 0.1.0 baseline, and reports ready/missing/unrecognized/incompatible runtime states with local override support; `packages/app/production.blood` validates safe output/staging targets, detects output/source and workflow-input overlap, classifies current/stale/unmanaged output, and builds publish/cleanup plans that preserve unmanaged files and never infer stale cleanup without a build record; `packages/editor/content_tree.blood` classifies content/data/include/config paths, parses simple front-matter title/draft/date/permalink metadata, computes clean URL hints and draft/future status, and builds a deterministic content tree projection. Production export and the media/template modules remain unwired; the content tree and content browser are wired in the next bullet.
- **Project/runtime shell wiring:** The desktop now probes the effective Bouze executable with `bouze --version` on startup and passes the captured output to `bouze_runtime_select`. It calls `project_detect` for the active project, opens the detected content-root page by default, uses detected output and workflow settings, and displays the config source, resolved workflow path, and the runtime version or actionable missing/incompatible state. Builds are gated on runtime readiness: the preview loop still serves and validates but completes generations as failed without spawning Bouze when unavailable. Windows ARM64 smoke tests verified a ready real Bouze state serving a preview, the missing-runtime warning with no crash, and a custom `bouze.yml` (`site.content: pages`) auto-detected with `pages/page.md` opened and `/page/` served.
- **Content browser, media planning, and starter templates (2026-12-28):** Added `packages/editor.ui/content_browser.blood` with grouped sections/pages/assets/folder data/site data/includes/config rows, title and output-URL subtitles, draft/future markers, selection state, Refresh, and headless render/pointer tests consuming the existing content tree. The desktop now renders a left content pane, builds the tree from watched project files using configured content/data/include roots (metadata parsed against the current UTC date), refreshes it on saves, build completions, and Refresh, and opens selected text entries in tabs with Markdown defaulting to Visual mode. Added pure `packages/app/media.blood` import planning: extension classification, traversal-safe relative asset paths, ASCII-case-insensitive collision-safe renaming without overwrite, relative POSIX references, Markdown/HTML escaping, and Markdown image insertion as a revision-safe `EditPlan`. Added three stock-Bouze starter packs under `templates/landing`, `templates/blog`, and `templates/docs` with layouts, navigation, data, 404 pages, responsive accessible CSS, and template READMEs; all three build with the stock `bouze` executable. Media picker/drag-drop UI and starter creation UI remain unwired.
- **Parallel MVP models and Visual controls (2026-12-28):** Added pure, tested modules for the next MVP slices: `packages/app/production_host.blood` wraps the production model with staging preparation, safe publish/record tracking, unmanaged-file preservation, and confirmed cleanup; `packages/app/page_ops.blood` plans page creation, duplication, rename/move, confirmed deletion, and simple internal-link updates/reporting; `packages/editor/metadata_form.blood` provides lossless YAML front-matter field/list/bool edits with comment/order preservation and TOML raw fallback; `packages/app/template_manifest.blood` defines the versioned `.bouze/site-crafter/template-manifest.json` model, managed/observed detection, settings data/CSS plans, and structured section schemas; `packages/editor/content_tree.blood` now parses collection/tags metadata with folder-data cascade helpers; and `visual.blood`/`visual_view.blood` add nested container cards plus inline table-cell and container-title editing via the additive `visctl_draw_visual_editable` view and edit plans. Shell wiring for template settings/sections and remaining editor controls lands in later slices.
- **Vendored BloodUI widgets (2026-12-28):** Reviewed and vendored the selected MIT-licensed BloodUI components (styles/theme tokens, icon, button, divider, label, input, textarea, checkbox, select, combobox, dialog, alert dialog, alert, toast, empty, progress, spinner, tabs) into `packages/blood_ui`, keeping upstream namespaces and source paths. The closure compiles with Blood 0.0.25; local adaptations are `Copy` on two palette structs and two upstream-signature lint allowances in root `blood-lint.json`. Added `src/vendor_tests.blood` headless coverage for theme tokens, form/status widgets, and root-stack dialogs/toasts. The package is wired into the desktop shell in the following slice.
- **Shell foundation slice (2026-12-28):** The desktop now depends on the local `blood_ui` package and adapts Site Crafter's dark/light `ui.Theme` palette to BloodUI semantic tokens (`apps/desktop/shell_ui.blood`). `shell_root_stack` mounts shell content below the root overlay layer, with a BloodUI toast layer wired to save results and dismiss actions. Markdown Visual mode now uses `visctl_draw_visual_editable`; inline table-cell and container/nested-container title edits resolve through exact-source `visctl_*_plan` helpers, nested container kinds cycle via existing kind edits, and the source editor focus id accounts for the root stack/workspace path. Headless tests cover the theme adapter and toast state; Windows ARM64 smoke verified inline table/container title edits persist exactly, source focus/typing saves, and a save toast renders and dismisses.
- **Parallel MVP wave 2 (2026-12-28):** Added pure tested models for preview modes and build overrides (`preview_control.blood`: draft vs production-equivalent `--no-drafts`, optional `--date`/`--parallelism`, labels and argument assembly), offline deterministic ZIP export (`export_zip.blood`: store-only ZIP, CRC32, UTF-8 paths, central directory), app-global preferences and recent projects (`preferences.blood`: versioned JSON, OS app-data paths, atomic persistence, deduplicated/capped recent list), effective workflow inspection/validation and conservative materialization planning (`workflow_model.blood`), and lossless site/Markdown settings parsing/edit planning with inert-key and unsafe-output handling (`site_config.blood`). The content browser now renders collection and tag badges for pages with known metadata using the content tree cascade helpers. Wave-2 shell wiring remains pending except for the collection badges, which flow through the existing browser.
- **Metadata form and page operations shell wiring (2026-12-28):** The desktop header exposes Metadata for Markdown files and Pages for managed content files, rendered as BloodUI root-stack dialogs in `apps/desktop/authoring_ui.blood`. Metadata edits use the lossless front-matter model across Basics, Taxonomy, Flags, and Custom tabs; Apply updates the active tab through a revision-checked edit and requires Save to write, while Cancel leaves the editor unchanged. Page operations plan create, duplicate, rename, move with reference preview and confirmation, and delete with project-trash fallback from configured content roots; after each operation the content tree refreshes and selects the active page. Windows ARM64 smoke tests verified metadata cancel/apply preserving comments, tags, and unknown keys, create/duplicate/rename/move/delete UI flows, and real Bouze preview diagnostics/recovery.
- **Parallel MVP wave 3 (2026-12-28):** Added pure tested host models for static export (`packages/app/export_host.blood`: destination validation, clean published-file selection and copy, collision policies, deterministic ZIP archive writing, and exported-site Reveal/Preview plans), diagnostics navigation (`packages/app/diagnostic_nav.blood`: project-relative source targets, UTF-8 offsets, full raw-log view data, and safe open plans), startup/recovery state (`packages/app/startup_state.blood`: CLI precedence, missing-project fallback, project probing, recovery summaries, and external-edit conflict choices), inspection-only workflow probing (`packages/app/workflow_host.blood`: `--print-workflow` capture and source fallback), and preview viewport presets (`packages/app/preview_viewports.blood`). Added optional versioned `.bouze/site-crafter/template-manifest.json` manifests with editable settings, navigation schemas, structured home-page sections, and new `_includes/home.html` layouts for the landing, blog, and docs starter packs; all three still build with stock Bouze 0.1.0 without app-side state. Wave-3 shell wiring remains pending.
- **Production build and cleanup shell wiring (2026-12-28):** Added a Production dialog in `apps/desktop/production_ui.blood` showing output, production staging, and machine-local build-record paths; it runs production builds through `production_host_run_export` with drafts excluded, requires explicit confirmation before overwriting unmanaged output files, and exposes record-backed stale cleanup preview/apply. The shell stores the workflow argument and production staging/record paths, defaulting staging and records to app-data locations with `SITECRAFTER_PRODUCTION_STAGING` and `SITECRAFTER_PRODUCTION_RECORD` overrides, and refreshes cleanup state after publishes. Headless tests cover path keys, diagnostic lines, cleanup summaries, and publish/confirmation/failure state transitions; Windows ARM64 smoke verified the dialog and a real Bouze production publish with build-record creation.
- **Parallel MVP wave 4 (2026-12-28):** Added pure tested shell-support modules: `packages/app/production_export_flow.blood` models the production/export/cleanup/ZIP/preview flow over `production_host`, `export_host`, and `export_zip`; `packages/app/template_form.blood` tracks settings and structured-section drafts, validation, resets, and lossless manifest edit plans; `packages/app/diagnostic_open.blood` revalidates diagnostic targets, computes clamped UTF-8 offsets, and loads bounded source context through MemFs-safe reads; and `packages/app/workflow_panel.blood` projects workflow host/model results into ordered rows, selection, expand/collapse state, and provenance labels. The desktop shell uses the export controller and diagnostic adapter. Template forms and workflow inspection still need shell wiring.
- **Desktop diagnostic navigation (2026-12-29)** Preview and production builds share a paged diagnostics panel. Open a project reference to focus Source mode at its line and column. Navigation checks the file before opening and locates the caret against the current tab, preserving unsaved edits. The Build log shows the command, exit code and complete captured output. It opens automatically for unparsed failures.
- **Desktop folder and ZIP export (2026-12-29)** After publishing, choose **Export** in Production, enter an absolute destination, and review the Empty, Merge, or Overwrite plan. The shell rechecks the plan before copying. **Save ZIP** writes the exported files to a sibling archive and refuses an existing archive. Reveal and HTTP preview remain disabled pending desktop integration.
- **M3 recursive containers and table controls (2026-12-29):** Visual container cards now render source-ordered sections through nested containers and tabs, including loose text between and after nested cards, using a stack-based walk over the parser's sorted container openers. Editable body lines use native fields that emit exact single-line `EditPlan`s, while Liquid, raw HTML, fences, protected ranges and container syntax stay read-only. Table controls insert, append and remove columns in one transaction while preserving alignment, padding and line endings; complex cells route to Source, protected and final columns cannot be removed, and ragged tables fall back to Source. Table cell fields edit plain content with escaped pipes, backslashes and edge spaces (`&#32;`), and clearing an unbordered edge cell keeps the cell explicit.
- **M4 inline Visual projection (2026-12-29):** Added the pure `inline_projection` model with reversible UTF-8 display/source run mapping, whole-run replacement and formatting plans, and a native-field diff plan. Supported blocks render styled read-only runs with an **Edit** control backed by Blood's native text field; committed field changes map back to one contiguous source run, structural edits are rejected, and formatting buttons toggle whole runs while preserving link destinations. Protected or complex blocks fall back to block Source editing. Undo/Redo commands now group per-tab sessions into inverse transactions that span multi-splice table/container operations and work across Source and Visual modes (Ctrl+Z, Ctrl+Shift+Z, Ctrl+Y).
- **M4 Source highlighting (2026-12-29):** `draw_source_with_highlights` keeps the native editable Source field mounted and adds a read-only token-colored projection built from path lexers, Markdown block/inline source spans and a quote-aware CSV/TSV tokenizer, clipped on UTF-8 boundaries and across CRLF lines. Show/Hide highlights toggles the projection and refocuses the native field.
- **M4 Blood boundary (2026-12-29, rechecked on 0.0.26):** Blood 0.0.26 adds public `ui.doc.Selection` helpers, focus input events, input masks, and public accessibility node rectangles, but the Windows UIA provider still exposes edit values as read-only `ValuePattern` with no `TextPattern` or accessible text ranges, and `pkg/ui` still has no public rich-run hit-test or selection-range provider. Per §6.2, Visual inline editing stays on the native field, and the interactive Source surface keeps the native field as its input, IME, and accessibility path until upstream Blood provides accessible text ranges (tracked as `vsf2`).
- **M4 interactive source surface (2026-12-29):** Added `source_surface.blood`, a UTF-8- and CRLF-safe monospaced layout model with word wrapping, grapheme-aware pointer hit testing, caret geometry, and selection rectangles. The Source view now paints syntax-colored runs, selection, and caret in an interactive layer behind a transparent native `SharedDocument` field; preedit uses the same surface geometry, focus is tracked through `Focus`/`Blur` input, and syntax highlighting is enabled by default. The native field remains mounted for keyboard, clipboard, IME, and accessibility, so the existing Source/Visual modes and host edit pipeline are unchanged.
- **Verification:** `blood check` passes, `blood lint` reports 0 findings, `blood test` passes 426 tests, and the Windows ARM64 desktop and spike builds succeed. The three starter templates build with stock Bouze 0.1.0 and produce navigation, 404 pages, and custom CSS. Windows ARM64 desktop smoke tests verify the content browser renders draft/future markers, syncs an externally added page after a rebuild, and opens a selected page in Visual mode; metadata and page-operation UI smokes verify lossless field edits plus create, duplicate, rename, move, and trash-backed deletion; production shell smoke verifies the Production dialog and a real Bouze production publish with build-record creation; M3/M4 smokes verify Source typing/save, read-only Source highlighting while editing, inline Visual formatting with undo/redo, recursive container body edits, and table column edits preserving exact Markdown bytes.
- **MVP gaps shell integration (2026-12-29):** Wired the remaining MVP surfaces into the desktop shell. `launcher.blood` and `workspace_ui.blood` add the launcher window, Projects dialog with recent projects, starter creation from bundled templates, close-unsaved confirmation, startup recovery restore/discard, and external-edit conflict choices. `media_ui.blood` adds path and picker import, choice of project-relative asset folder, alt text, source info (image format and dimensions when readable), collision-safe copy, and relative image reference insertion through `media_flow`. `template_ui.blood` renders manifest-driven settings and structured home-page section forms through `template_form`, with lossless manifest edit plans and lossless atomic file application. `find_bar` and `tab_strip` now expose visible closeable document tabs and wired find/replace controls. Preview controls add draft vs production-equivalent mode, viewport presets, and optional `--date`/`--parallelism` overrides. Production and Export expose Reveal output/export actions and a loopback exported-site preview over `export_preview`. The editor toolbar and command host add footnote, inline math, math block, and typed Mermaid, Graphviz, and chart fence insertion, restricted to Markdown files.
- **MVP gaps verification (2026-12-29):** `blood check` passes, `blood lint` reports 0 findings, `blood test` passes 468 tests, and the Windows ARM64 desktop and spike builds succeed. Windows ARM64 desktop smokes verify the launcher and starter creation, Template dialog, tab strip, find/replace, media import and collision-safe copy, draft vs production-equivalent preview controls, recent projects, Production publish, folder export, and loopback exported-site preview. Workspace smokes verify crash-recovery persistence and restore, clean external-edit auto-reload, and dirty external-edit conflict choices (keep local or reload from disk) while leaving disk files unchanged until Save.
- **M5 hardening (2026-12-29):** Added performance-budget tests for 500- and 5,000-page content trees, large Markdown projection and highlighting, and a 200-step workflow graph; build supersession now aborts the previous child before spawning a replacement, preview coalescing/stale-completion behavior is tested, and build output polling uses zero-timeout pipe reads so the UI thread never blocks during a build or window close. Modal Escape-key handling no longer quits the app while a dialog is open, Export's destination field has a proper accessible name, and the Media dialog can open the selected image in the system viewer. The Source editor now handles Ctrl+A/C/X/V clipboard shortcuts through the public UI host clipboard, preserving exact UTF-8 and line-ending normalization, while IME preedit rendering and composition events remain covered by headless source-view tests. ARM64 smokes now cover all three starter templates, template settings and structured sections, draft-to-published metadata, folder and ZIP export, a `/docs` preview subpath, Settings, Workflow, Runtime, History, Search/commands, missing-page explanations, GitHub Pages save, clipboard paste/undo/cut/restore, and closing while a follow-up build is active.
- **V1 foundations (2026-12-29):** Wired the first V1 tracks into the desktop shell over pure, tested modules: machine-local runtime and per-project workflow selection (`local_settings.blood`); CFG-01 site/Markdown settings editing over `site_config.blood` with lossless plans and directory-change confirmation; CFG-02 effective workflow inspection over `workflow_host.blood`/`workflow_panel.blood`; CFG-03 lossless workflow step editing, materialization, diff, undo, and BLD-06 guided feature recipes; PRJ-06 bounded, clearable save history with diff and whole-document restore; PRJ-07 explicit verified Bouze runtime downloads with SHA-256 checks and app-data installation; BLD-07 advisory missing-page explanations; PUB-02 GitHub Pages workflow review, save, commit, and confirmed push; and DEV-01 project-wide search plus a command palette with keyboard shortcuts.
- **M5/V1 verification (2026-12-29):** `blood check` passes, `blood lint` reports 0 findings, `blood test` passes 529 tests, and the Windows ARM64 desktop and spike builds succeed. ARM64 smokes verify the MVP loop (launcher, starter creation, template/metadata editing, find/replace, media import, preview controls, production publish, folder/ZIP export, exported preview, recovery, and external-edit conflicts), all three starters building with stock Bouze, Settings/Workflow/Runtime dialogs, History/Search/commands/missing-page/GitHub Pages flows, verified runtime download/SHA-256/install/activation, clipboard paste/undo/select-all/cut/restore with exact UTF-8, and closing while a follow-up build is active aborting the child without overlap. IME preedit rendering and composition events are covered by headless source-view tests; the ARM64 smoke host has no IME keyboard layout installed.
- **Page and scope inspector (2026-12-29):** Added `page_inspector.blood` and the desktop Inspector dialog for open content pages. It shows merged metadata precedence across page front matter, the folder data chain, site data, settings, and layout fallback; resolves layout chains through `_includes/`; and labels Liquid, pagination-dependent, and step-generated values unresolved instead of guessing. Model and dialog tests cover overrides, inheritance, missing layouts, cycles, and unresolved values. Native ARM64 smoke verification opened the dialog against a real project and confirmed the rendered metadata and layout chain; `blood check`, zero-finding `blood lint`, 547 tests, and both ARM64 builds pass.
- **Reference navigation (2026-12-29):** Added `reference_nav.blood` and the desktop References dialog for the active project file. It collects front-matter layout targets, literal Liquid include/render targets, and Markdown/HTML links and images through the existing reference scanner; resolves relative links including extensionless page paths and percent-encoded names, maps root-relative URLs to content-tree pages or content-root assets, and reports missing or dynamic targets without guessing. The Editor footer opens the dialog with per-reference **Open** actions that reuse the normal tab activation flow. Model and dialog tests cover resolved/missing/unresolved cases, duplicate references, HTML assets, CRLF input, and navigation buttons.
- **Source editor ergonomics (2026-12-29):** Added `ergonomics.blood` with pure, UTF-8-safe `EditPlan` operations for auto-pairing brackets and quotes, Enter list continuation and indentation carry, Tab/Shift+Tab line indentation, duplicate/move line, and task checkbox toggling. The document input projection now routes key-path editing through those plans, while the desktop source view maps Shift+Tab, Ctrl+D, Alt+Up/Down, and Ctrl+L. Tests cover CRLF preservation, selected line blocks, caret/selection tracking, apostrophe-safe quote pairing, and no-op boundaries.
- **Advisory checks and deterministic completion (2026-12-29):** Added `advisory.blood` for non-blocking configuration schema, `frontmatter.require`, and missing literal layout/include warnings with file/line locations; added `editor_completion.blood` for front-matter keys, layouts, includes, data roots, collections, tags, and documented config keys. The desktop exposes Checks and Complete dialogs, Ctrl+Space, open-source actions on Inspector layers/layouts, and data references in References. `reference_nav` now resolves `site.data.*` roots to `_data` files. Model and dialog tests cover unknown/inert config keys, required keys, missing references, context-specific candidates, and opening warnings.
- **Workspace session restore (2026-12-29):** Added `workspace_session.blood` with a deterministic length-prefixed codec and machine-local per-project session files in app data. The desktop restores open tabs, active tab, cursor/selection, Source/Visual mode, and sidebar state on project reopen, and persists changes during host polling and on quit. Tests cover UTF-8 paths, malformed payloads, active-index clamping, and per-project file keys.
- **Source view navigation and layout polish (2026-12-29):** Source outline entries can be clicked to jump to their source spans, outline fold controls collapse/expand nested outline ranges using `FoldRange` data, the toolbar is constrained to a scrollable region, and the outline width/height adapts for smaller windows. Headless tests cover the polished outline controls and source helper behavior.
- **Full pages for site tools (2026-12-29):** Media, Build workflow and Site settings open in the editor area beside the sidebar instead of as dialogs, and keep unsaved drafts when left (`pages_ui.blood`). Media is a new library (`library_ui.blood`) with thumbnails decoded by the pinned Blood `image` package, one per host tick, and insertion into the open page. Runtime selection is a section of Site settings. Save history is a view of the open file with wall-clock save times. Page operations moved to the page toolbar's **Page** menu.
- **Side panel, Sections and completion popup (2026-12-29):** Page details, References and Checks open in one panel beside the editor instead of as dialogs (`side_panel_ui.blood`); it covers part of the editor when the main area is under 820 points wide. The page inspector is the lower half of Page details and the missing-page explanation is part of Checks. The Template dialog is gone: its site-wide settings are sections of Site settings and page sections are a view of the open page (`sections_ui.blood`), including the landing template's `index.html`. Completion is a popup at the cursor drawn by the source view (`source_popup.blood`). Page detail drafts are kept per tab and section drafts per page. Missing-page explanations now report pages that the last good build wrote, and blame a `match` rule only on steps that decide whether a page is written. Quitting, closing the window and switching sites list unsaved work and ask first (`quit_ui.blood`).
- **Collection fields (2026-12-30):** Page details also shows the fields that the pages of the same collection use. `front_fields.blood` infers each one as text, number, switch, date, list or Source-only from the front matter, and writes it back with its YAML type. `collection_fields_ui.blood` draws the controls, the values other pages share, and the folder or layout a missing value comes from. Schema files are not built yet.
- **Data form (2026-12-30):** YAML files in the data folder open as a form in the main area, behind Form and Source tabs like those of a page. The form is the default when the file has values or entries to show; opening a place in the file, such as a search result, uses Source. `data_form.blood` takes a file apart into values or list entries, treats each entry as front matter, and only offers the form when joining the parts gives the same bytes. `data_form_ui.blood` edits one entry at a time and adds, moves and removes entries. A list or group inside an entry is un-indented and read as a small data file of its own, so the same code edits every level; the form keeps the path to it. Entries in braces keep their braces. `data_json.blood` and `data_csv.blood` show JSON objects and CSV rows as front matter too, compare what comes back with what was shown, and write only the values or cells that differ. CSV follows Bouze: all values are text, blank lines are rows, and cells past the header are ignored. TOML and XML stay in Source. YAML and JSON folder settings in the content folder use the same form; emptying one of their fields removes the line, because Bouze lets an empty value override the one from a folder further up. They can also gain a setting, with `data_form_add`; data files get new values in Source. `data_schema.blood` reads the JSON Schema that a file names with `# yaml-language-server: $schema=` or `"$schema"`, from the site only: titles, descriptions, types, `required`, `enum`, `const`, local `$ref` and `allOf`. The form checks changed fields and new entries against it; the rest of the file is not validated. **Make a schema** writes a first schema from the entries to `_schemas/` beside the data folder and links the file to it; a type is only written when all values agree, and fields are only required from three entries up.
- **Outline tree (2026-12-29):** The source outline is an indented tree (`outline.blood`, `source_outline.blood`). Rows carry an id, class, Liquid condition or YAML value, one-line inline tags are left out, and the part holding the caret is marked. Files with nothing to list give the room to the editor.
- **Split view and line commands (2026-12-29):** Markdown has a third view, the source with the rendered page beside it (`source_preview.blood`). The page has no scroll position of its own: the block at the source's reading point is placed at the same height, and estimated heights only affect blocks far from it. Under 600 points wide the source is shown alone. The view is saved as session mode 2. Heading, List and Quote act on whole lines (`line_format.blood`) and refuse front matter and code. The status bar shows line, column and word count. Deleting a page offers Undo until the next notice (`restore_ui.blood`), and empty views say what belongs there and offer the next step (`shell_page_empty`).
- **Appearance and icon toolbars (2026-12-29):** Toolbars use icon buttons with tooltips (`toolbar.blood`, `icons.blood`), and the source outline can be hidden from the toolbar. The Appearance page (`appearance_ui.blood`) offers eight presets with light and dark sides, a System mode that follows Windows, and separate fonts and sizes for the app, page text and code. Choices are saved in `preferences.json` and also apply to the launcher. Drawing code reads the look from the `serum.Appearance` service instead of taking a mode.
- **YAML editing (2026-12-29):** `yaml.blood` reads YAML line by line for colors, Enter/Backspace indentation and a list of likely mistakes (tabs, repeated names, uneven indentation, missing colons, open quotes and brackets, values that need quotes). It covers YAML files and page front matter, never blocks saving, and leaves Bouze the authority on validity. The source surface draws indentation guides, underlines mistakes and says what is wrong beside the line; Checks lists them with line numbers. Mistakes that are normal mid-typing wait until the caret leaves the line. Settings suggestions now include build steps and values, and a chosen name brings its colon.
- **Help (2026-12-29):** The Help page (`help_ui.blood`) holds 77 topics in eight groups: the app, writing pages, how Bouze 0.2 works, every `bouze.yml` setting, one topic for each build step, how-to recipes and troubleshooting. The text is Markdown in `packages/app/help_*.blood`, drawn by the editor's own preview (`draw_reading`). F1 opens the topic for what is on screen; the start screen, the page headers, a selected build step, the build problems and the "Preview is off" bar link to it, and Ctrl+P lists matching topics after files. Tests fail when a setting or step has no help, a link leads nowhere, a YAML sample has a mistake, or the standard steps differ from the ones the app writes.
- **Liquid suggestions (2026-12-29):** `liquid_completion.blood` completes tags, filters, values and include files inside Liquid, using the lists Bouze documents. It follows open blocks, loop variables, `assign`, data files, folder data and front matter to know what comes after a dot, without evaluating anything. The list opens by itself where a name begins and closes again elsewhere; Ctrl+Space asks for it anywhere. Taking a tag also writes its closing braces and puts the caret where the value goes. The site's files are read at most every ten seconds while typing.
- **Plugins, first part (2026-12-29):** Plugins add themes and snippets, following `docs/plugin-design.md`. `plugin_yaml.blood` reads the part of YAML they use, `plugin_manifest.blood` checks `plugin.yml` and reports mistakes by line, and `plugin_files.blood` reads folders and ZIP files with limits, refusing links and paths that leave the folder. `plugin_install.blood` writes to a temporary folder, moves it into place, and puts right an install that was stopped halfway. The Plugins page (`plugins_ui.blood`) shows a plugin before installing it, and has a switch for each plugin and for its snippets in the open site. Which plugins are on is saved in `plugins.json` in the app data folder. Snippets are in the Insert panel and in the Ctrl+Space list. `examples/plugins` has a theme and a snippet plugin that the tests also use. Starters, recipes, help topics and scripts are not read yet, and a plugin with them is refused with a message.
- **Plugins, second part (2026-12-29):** Plugins can also add site starters, recipes and help topics (`plugin_site.blood`). A starter's `bouze.yml` is read strictly, because Bouze's `run` steps start programs: only Bouze's own steps are allowed, and no path may leave the site. Recipes add text files and named steps, which the app's own recipes put in place. The Build workflow page lists them under "From plugins" and now shows the text of every new file before it is added, for its own recipes too. If a file can't be written, the ones before it are taken away again. Undo keeps a file that was changed since. Plugin help has a group of its own on the Help page. `examples/plugins` has two more plugins: the landing page starter, and a notice box with a recipe, a snippet and help.
- **Plugins, third part (2026-12-29):** Plugins can add commands, checks and suggestions, written in Lua. `packages/plugins` runs them with Blood's own `pkg/lua`. It declares no capabilities and gives scripts no functions of its own, counts steps and memory, and refuses any result that doesn't fit the text. `plugin_script.blood` reads what a plugin offers from `plugin.yml`, and `plugin_scripts_ui.blood` puts it in the app: commands in Search, notes with a Fix button in the Checks panel, and suggestions in the list beside the caret. Checks run one at a time once typing pauses. Something that fails three times in a row is switched off until it is turned on again on the Plugins page. `plugins.json` records what each plugin's scripts were allowed to read, and they don't run if the plugin asks for more. `examples/plugins/better-writing` has two commands, a check and a suggestion.
- **Plugins, fourth part (2026-12-29):** Tools for plugin authors. A plugin installed from a folder has a Reload button and a command in Search, which read the folder again (`plugin_reload` in `plugin_install.blood`). Mistakes, and anything new to agree to, open the review instead. Errors have a Copy error button. `pkg/lua` gives no line for an error while a script runs, so `script_lines.blood` repeats the failed call with a copy of the script that notes each line, and the copied text has the last line that ran. Help has a topic on writing scripts, and a test runs its examples.
- **Settings suggestions (2026-12-29):** `config_completion.blood` suggests the names and values of `bouze.yml` for the place of the caret, with a description below the list. Descriptions come from the tables in the help topics. It covers `site`, `markdown`, step fields, the options of each step type, theme names, and `needs`, which leaves out steps that would wait in a circle. New steps come with the lines they need, and `steps` writes out the standard list. The list opens while typing, with Ctrl+Space, and from **Add a setting** in the toolbar. `markdown.links` and `markdown.broken-links` are now marked as having no effect, since Bouze 0.2 reads them and never uses them.

## 9. Milestones

- **M0 — Platform + TextSurface spike.** Minimal Blood `pkg/ui` app on Windows ARM64; `v.editor`/SharedDocument, DirectWrite, IME, `RichLayout`/`paint_text`, and headless lexer smoke test. Go/no-go for rich UI architecture.
- **M1 — Editor core (complete).** Pure Blood model, `pkg/md` + Bouze extension parser, language registry, HTML/CSS/Liquid/XML lexers, edit operations, line-state highlighting, source-span tests.
- **M2 — Source control (complete).** `v.editor` baseline, language-aware toolbar/commands, find/replace, fold/outline data, host save/reload, Bouze preview integration.
- **M3 — Markdown Visual, block-first (complete).** Block rendering, protected source cards, tables/tasks/code blocks, Source↔Visual mapping, recursive container/tab body editing, and table column controls.
- **M4 — Rich Source and inline Visual (interactive Source; accessible text ranges upstream-gated).** Interactive syntax-highlighted Source surface for all supported languages with model-driven wrapping, caret, selection, and hit testing behind the native `SharedDocument` input/IME/accessibility field; inline Visual editing continues through native fields. Full accessible rich text ranges wait on upstream Blood.
- **M5 — Hardening.** Performance, external edits, accessibility, Windows ARM64 smoke tests, documentation.

## 10. Testing and verification

- Unit tests for spans, front matter, Markdown extensions, protected Liquid/HTML, lexers, line state, and every edit operation.
- Property/round-trip tests: no-op open/save is byte-identical; a command changes only its declared source ranges; protected blocks are never modified; Unicode/emoji/CRLF/LF/BOM survive.
- Lexer tests for HTML/CSS/Liquid composites and comment/bracket/fold metadata.
- UI controller tests with `ui.FakeShell` / headless scene; Windows ARM64 real-device smoke test for editor input, IME, clipboard, and rendering.
- Performance tests on large Markdown/HTML/CSS files for visible-line lexing, relayout, and typing latency.
- Finish gate: `blood test`, then `blood check`, `blood lint`, and `blood build` for binaries; test the native `windows-arm64` artifact.

## 11. Risks and decision points

| Risk / decision | Mitigation |
| --- | --- |
| Blood Windows ARM64 target and `pkg/ui` are experimental | M0 spike; fallback to Windows x64 emulation or upstream fixes; keep core pure and portable |
| No ready rich inline editor in `pkg/ui` | Validate `TextSurface`; stage block Visual mode; gate inline Visual on IME/accessibility |
| Bouze extension rules can drift from editor parsing | Use Bouze fixtures; keep real Bouze build authoritative; protect uncertain syntax |
| `pkg/syntax` lacks HTML/CSS/Liquid | Add local pure-Blood lexers; consider Bouze's pure-Blood TextMate engine for future breadth |
| Large-file syntax/relayout cost | Incremental line lexers, visible-window layout, caching by revision, benchmarks |
| Preview rendering and Bouze runtime on Windows ARM64 | Separate platform decision: WebView2/system browser and emulated x64 vs native ARM64 Bouze |
| Blood pre-alpha API churn | Pin toolchain/package lock; isolate `pkg/ui` behind editor view interfaces; run contract fixtures |

## 12. Immediate next step

Continue M5 hardening within the M4 boundary: keep rich Visual editing on native fields and the Source surface backed by the native `SharedDocument` field, and track upstream Blood accessible text ranges and selection reporting (`vsf2`) before replacing the native accessibility path.
