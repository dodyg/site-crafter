# Site Crafter — Product Requirements Document

| Field | Value |
| --- | --- |
| Status | Draft for review |
| Version | 1.2 |
| Date | 2026-12-28 |
| Product | Site Crafter desktop application |
| Build engine | Bouze static site generator |
| Bouze baseline | v0.2.0; docs and source reviewed at `main` commit `5394884` (2026-12-28). The v0.2.0 tag prints `bouze 0.1.0` as its version |

This document defines the product, user experience requirements, release scope, and Bouze integration contract for Site Crafter. It deliberately does not select the desktop UI framework, implementation language, or packaging technology.

## 1. Product summary

Site Crafter is a local-first desktop application for creating, editing, previewing, and building static websites with [Bouze](https://github.com/sebastienros/bouze). It turns Bouze's file-based build model into a guided desktop workflow without hiding or replacing the underlying project: every site remains a normal Bouze folder that can be opened in another editor and built with the stock `bouze` executable.

### Problem

Bouze is a fast, capable static site generator with Markdown extensions, Liquid layouts, collections, search, feeds, checks, and a workflow DAG. Using it still requires a terminal, hand-written configuration, and knowledge of how `_content`, `_data`, `_includes`, `bouze.yml`, and the build steps fit together. Non-developers have no approachable path into that model, while developers lack a focused desktop environment for previewing, diagnosing, and maintaining a Bouze site.

### Product goals

- **G1 — Make Bouze approachable.** A new author can create, edit, preview, and export a complete static site without using a terminal.
- **G2 — Preserve Bouze fidelity.** Source files and the real Bouze build are always the source of truth; the app never substitutes a divergent renderer or proprietary project format.
- **G3 — Make changes fast and visible.** Local edits produce an automatic, reliable preview using the actual Bouze build, and failures preserve the last good preview with actionable diagnostics.
- **G4 — Stay safe with existing projects.** Opening a Bouze repository never migrates, reformats, or overwrites it implicitly; advanced content and configuration remain editable without loss.
- **G5 — Grow with the user.** A guided authoring shell is the default, with an on-demand source workbench for users who want direct control.

### Non-goals

- A hosted CMS or multi-user cloud editing platform.
- A general-purpose code IDE or replacement for Visual Studio Code.
- A freeform drag-and-drop HTML page builder.
- A fork of Bouze, a custom template runtime, or a plugin system for Bouze.
- Server-side code, databases, forms processing, e-commerce, or dynamic hosting.
- Automatic deployment without explicit user action and clear disclosure of where files go.

## 2. Target users

| Persona | Who they are | Primary jobs | What they need from Site Crafter |
| --- | --- | --- | --- |
| **Independent creator / small-site owner** | Writer, consultant, or small-business owner comfortable with documents, not build tooling | Start a site; write and organize pages; add images; adjust branding/navigation; preview; export or publish | Templates, plain-language controls, real preview, no YAML/terminal required for common work, a safe source escape hatch |
| **Bouze developer / consultant** | Developer or technically comfortable content engineer maintaining one or more Bouze projects | Open existing projects; edit Markdown, Liquid, and `bouze.yml`; understand the effective workflow; fix build failures; inspect changes; build and deploy | Direct source access, fast build/preview loop, validation, workflow visibility, diagnostics mapped to files, Git awareness |

The primary MVP audience is the independent creator using an app-provided template. The developer persona is a first-class secondary audience: existing Bouze projects and direct source editing must work from the first release.

## 3. Product approach and decision

Two distinct approaches were explored in parallel:

| Approach | Core idea | Strengths | Main risks |
| --- | --- | --- | --- |
| **A — Author-first publishing studio** | Hide Bouze behind templates, structured forms, a friendly editor, and one-click preview/export | Lowest barrier for non-developers; clear product wedge; templates solve most site needs | A visual editor can corrupt Liquid/Markdown; hiding source limits advanced projects; easy to drift from actual Bouze output |
| **B — Developer-grade Bouze workbench** | A focused IDE-style workspace around source files, workflow, builds, and diagnostics | Highest fidelity and power; strong fit for existing projects; leverages all Bouze features | Small audience; competes with mature editors; does not solve the non-developer problem |

### Decision

**Combine the approaches, with Author-first as the default experience and the Source Workbench as a progressive layer.**

- The default shell and project templates optimize common authoring: content browser, structured page sections for managed templates, page and metadata forms, Markdown editing with Bouze-aware inserts, media, brand/navigation settings for supported templates, live preview, production build, and export.
- Source editing is never hidden or locked away. Any page, layout, data file, or configuration file can be opened directly, and unsupported or complex constructs automatically remain in source form.
- Both modes share one project model, one build orchestrator, one preview server, and one diagnostics pipeline. Bouze is always the compiler.
- The deepest developer features (project-wide search, Git panel, workflow recipes/editing, deployment) ship after the author-first core, without being designed out of the architecture.

Two ownership modes keep guided editing safe:

- **Managed project** — created from an app starter template whose app-side theme manifest describes editable page sections and design fields. Structured editing is available only for files that match that schema. The manifest lives under the project's ignored `.bouze/site-crafter/` directory; the site still builds and remains editable without it.
- **Observed project** — opened from disk without a compatible theme manifest (or customized beyond it). The app never claims ownership or restructures custom layouts: pages use rich Markdown, metadata forms, and source editing, while preview, build, diagnostics, and export remain fully available. Structured editing may be offered only for conservatively detected, compatible pages with explicit opt-in.

This combination is preferred over either approach alone because it creates a defensible local-first product: easier than raw Bouze for authors, and more focused than a general editor for people who maintain Bouze sites.

## 4. Product principles

1. **Bouze is the compiler.** Preview, production builds, and diagnostics come from running Bouze, not from a lookalike renderer.
2. **Files are the product.** Everything a user creates is ordinary project source. Deleting the app or its metadata must leave a working Bouze site.
3. **Progressive disclosure, no dead ends.** Guided controls cover common work; when a project exceeds those controls, the user is taken to the exact source file rather than blocked.
4. **Structured content, not DOM editing.** Visual controls edit a theme-defined content model and ordinary source files, never arbitrary generated HTML. Pages outside a known model use Markdown/source editing.
5. **Never surprise the source.** Form and toolbar edits must preserve untouched content, custom front matter, Liquid tags, and user formatting. When preservation is uncertain, use source editing.
6. **Last good preview.** A failed build never replaces the last usable preview; errors are shown beside it.
7. **Safe by default.** No implicit migration, no silent deletion, no arbitrary project scripts, no background network uploads.
8. **Local-first and private.** Authoring, previewing, building, and exporting work offline once the app and Bouze runtime are present.
9. **Fast feedback, honest limits.** Rebuilds are debounced and cancellable. The app does not promise incremental compilation that Bouze does not provide.

## 5. Release slices

| Slice | Purpose | Contents |
| --- | --- | --- |
| **MVP** | Ship a complete local site-making loop for templates and existing Bouze projects | Project creation/opening, bundled Bouze runtime selection, content browser, structured sections for managed templates, page/metadata editing, Markdown and source editor, media, template brand/navigation settings, live preview, safe production build, diagnostics, static export, recovery and safety |
| **V1** | Make the product a strong daily workbench | Project-wide search and command palette, site/Markdown settings editor, effective workflow view and editing/materialization, verified Bouze runtime downloads/updates, advisory validation, page/scope inspector, missing-page explainer, Git status/diff/commit, guided recipes, GitHub Pages handoff, local save history, responsive preview presets, additional templates |
| **Later** | Extend reach without diluting the core | Additional deployment providers, template sharing, bulk content operations, image optimization, optional collaboration features, platform expansion where Bouze supports it |

Out of scope for every slice unless explicitly reprioritized: hosted CMS features, user accounts, real-time multiplayer editing, a visual HTML layout builder, a proprietary theme engine, and arbitrary plugin execution inside Bouze.

**MVP-0 — first vertical slice.** Before completing the rest of the MVP, build and validate a thin end-to-end slice: create or open a project (PRJ-01, PRJ-02), edit page Markdown/source (AUT-04, AUT-05), preview the real Bouze build with drafts (BLD-01, BLD-03), show diagnostics (BLD-05), and publish/export a clean production build (BLD-04, PUB-01) using verified runtime selection (PRJ-04). This slice proves the shared build/preview/export architecture; the remaining MVP requirements layer onto it.

## 6. Core user journeys

### J1 — Create a first site

A new user launches Site Crafter, chooses a starter template, enters a site name and folder, and lands in the editor. They open the home page, edit its structured sections (hero, services, call to action) and body text, import an image, adjust the site title and navigation in the template settings, and watch the preview update. They choose **Export site**, pick a folder, and receive the built static files.

**Success:** A complete, valid Bouze project exists; its preview matches a stock `bouze` build; the exported folder can be opened by any static host.

### J2 — Edit and preview an existing Bouze site

A developer opens an existing project. Site Crafter detects `bouze.yml` or `douze.yml` (or the inferred default workflow), custom folder settings, and the content tree without changing files. It builds the project and serves the last successful output. The developer edits a page in source mode, saves, and sees the preview reload. A build error appears in the diagnostics panel with the offending file opened on demand.

**Success:** First preview requires no configuration edits; the edit-to-preview loop works automatically; failures are actionable and preserve the previous preview.

### J3 — Move or rename a page safely

An author renames a page and moves it to another section. Before applying the change, Site Crafter shows the old and new URLs and scans known links. It updates simple relative links with confirmation, offers a redirect entry when the project supports redirects, and reports any references it cannot safely update.

**Success:** The page moves, the preview updates, and the user is warned about or protected from broken links.

### J4 — Enable a Bouze capability (V1)

An author wants site search or link checking. Site Crafter shows a plain-language explanation and the exact `bouze.yml` and source-file changes required (for example `headings` + `minisearch`, or `check-links`). After confirmation, it applies the changes, validates the resulting workflow, rebuilds, and reports success or errors.

**Success:** Optional Bouze steps can be adopted without hand-editing a DAG, and the resulting configuration is valid for stock Bouze.

## 7. Functional requirements

Conventions: **MUST** and **MUST NOT** are normative. Each requirement carries a release label (`MVP`, `V1`, `Later`). Acceptance describes the minimum evidence that the requirement is met.

### 7.1 Project and runtime

- **PRJ-01 · MVP · Create from a starter template.**
  The app MUST offer starter projects (at minimum: landing page, blog/personal site, documentation site). A generated project MUST be a valid Bouze project that builds with a stock `bouze` executable and opens without Site Crafter. Templates MUST produce responsive, accessible output and include sensible metadata, navigation, a 404 page, and a custom stylesheet.
  Starter templates MAY include an app-side manifest in ignored app state describing structured sections and design fields; that manifest MUST NOT be required to build or edit the project's source.
  *Acceptance:* Create each template, build it with the stock CLI, and open it in the app; no app-only runtime or source file is required to build.

- **PRJ-02 · MVP · Open existing Bouze projects without migration.**
  The app MUST open a folder containing a Bouze project, detect `bouze.yml`, `douze.yml`, or no config file (inferred default workflow), honor custom `site.content`, `site.data`, `site.includes`, and `site.output` paths, and allow selecting an explicit workflow file (`-w`). Opening MUST NOT rewrite project files. If a project already has `douze.yml`, the app MUST edit that file and MUST NOT silently create a `bouze.yml` that shadows it.
  *Acceptance:* Open fixture projects using each config case, custom directories, and invalid YAML; unchanged files remain byte-identical until the user edits them.

- **PRJ-03 · MVP · File-native project with isolated app state.**
  Site source files MUST remain the single source of truth. App preferences, caches, recovery buffers, and preview builds MUST live outside Bouze's source inputs and output (in OS application data or an ignored app-managed directory such as `.bouze/`). Project-scoped metadata that must travel with a site, including managed-theme manifests, MUST live under `<project>/.bouze/site-crafter/`; machine-local state MUST live in OS application data. The app MUST NOT add proprietary keys to `bouze.yml` or require proprietary files inside `_content`, `_data`, or `_includes`. Storage locations follow Section 8.5.
  *Acceptance:* Removing OS app state leaves a buildable site; removing `<project>/.bouze/site-crafter/` returns a managed project to source-editable mode; a project copied to another machine without app state opens in observed mode and builds; `bouze.yml` contains only keys accepted by Bouze.

- **PRJ-04 · MVP · Verified Bouze runtime selection.**
  The app MUST ship with a pinned, tested Bouze binary for each supported platform and use it by default, verifying its version with `bouze --version` before building. The app MUST allow the user to select another compatible local executable and MUST clearly display the active binary and version. A missing, incompatible, or corrupt bundled binary MUST produce an actionable error and allow manual selection; the app MUST remain usable offline with a valid bundled or local binary.
  *Acceptance:* A fresh install builds offline using the bundled binary; selecting a compatible local binary replaces it for subsequent builds; an incompatible or missing binary is reported without breaking project files.

- **PRJ-05 · MVP · Recovery, recent projects, and external edits.**
  The app SHOULD reopen the last project or present a recent-project launcher. Unsaved editor buffers MUST survive an app crash via recovery data. Files changed by another tool MUST be detected; clean buffers reload automatically, while dirty buffers show a conflict choice rather than overwriting either version.
  *Acceptance:* Simulate a crash with unsaved edits and recover them; edit a file externally while the app is open and verify reload/conflict behavior.

- **PRJ-06 · V1 · Local save history.**
  For files edited inside the app, the app SHOULD keep a bounded, user-clearable history of recent saves in OS app data (Section 8.5), with diff and restore actions. The history MUST NOT be required for builds and deleting it must leave the project valid.
  *Acceptance:* Restore an earlier save without Git; clear history and confirm the project still builds.

- **PRJ-07 · V1 · Verified Bouze runtime downloads and updates.**
  The app SHOULD allow an explicit install or update from Bouze's official GitHub releases, verifying the asset against the published SHA-256 checksum before use. Network or verification failures MUST be explained with retry and manual-location options. Runtime updates MUST NOT occur silently during a build and MUST remain separate from app updates unless release notes state otherwise.
  *Acceptance:* Download and verify a release asset; reject a mismatched checksum; attempt offline and show the recovery path; confirm no update starts during an active build.

### 7.2 Content authoring

- **AUT-01 · MVP · Content browser.**
  The app MUST show the project's actual content folder as a navigable tree, distinguishing pages, section folders, assets, folder data, site data, layouts/includes, and configuration. Pages MUST show their title and, where determinable, output URL/status; drafts, future-dated pages, and collection membership MUST be visibly marked when metadata is known. The tree MUST stay in sync with filesystem changes.
  *Acceptance:* Create/rename/delete files externally and in-app; the tree reflects reality without stale entries.

- **AUT-02 · MVP · Create, organize, and safely remove pages.**
  The app MUST support creating a page (title, filename/slug, section/folder, optional layout, collection/tags, draft, date), duplicating, renaming, moving, and deleting. The user MUST see the resulting source path and expected URL when it is determinable (custom Liquid permalinks may only be previewed after a build). Before rename/move/delete, the app MUST identify known internal references; simple relative Markdown/HTML links MAY be updated after confirmation, unsupported or dynamic references MUST be reported, and deletion MUST require explicit confirmation and use the OS trash where available.
  *Acceptance:* Perform each operation on a linked fixture; no file is silently deleted; updated links resolve; unsupported references are reported.

- **AUT-03 · MVP · Structured metadata editing.**
  The app MUST provide a form for common Bouze front-matter keys (`title`, `description`, `date`, `draft`, `future`, `tags`, `collection`, `layout`, `permalink`, `search`, `sitemap`, `noindex`, `robots`) plus custom key/value fields for YAML (`---`) front matter and preserve these structures on save. TOML (`+++`) files MUST always be editable in raw mode and MAY use forms only where lossless round-tripping is proven. The form MUST preserve unrecognized keys, nested values, ordering semantics, and untouched values; structures the form cannot represent safely MUST be edited in raw mode. For a page in a collection, the form also offers the fields its other pages use, with a control inferred from their values; the inference only advises and never rejects a value. YAML and JSON files in the data folder have the same kind of form for their values and for lists of entries, including lists and groups inside entries. CSV and TSV files show their rows as a table, and all their values are text. Validation errors MUST be shown without discarding the user's text.
  *Acceptance:* Round-trip fixture files with custom and nested YAML metadata; changing one field does not alter other keys or the body; saving without changes causes no semantic diff; TOML files survive raw editing.

- **AUT-04 · MVP · Bouze-aware Markdown editor.**
  The default editor MUST provide structured formatting for headings, emphasis, lists, links, images, blockquotes, tables, task lists, and fenced code, plus insertion helpers for Bouze-supported constructs: GitHub alerts, custom asides, tabs, footnotes, math, Mermaid/Graphviz/chart fences, and code-fence metadata. It MUST support a source toggle. Liquid tags, raw HTML, complex tables, or any construct the rich editor cannot represent with certainty MUST be kept as protected source blocks and edited as source; the editor MUST NOT silently rewrite or strip them.
  *Acceptance:* A round-trip test covering every supported Markdown extension and inline Liquid passes without content loss; unsupported constructs open in source mode.

- **AUT-05 · MVP · Full source editor.**
  The app MUST provide tabbed, syntax-highlighted editing for project text files including Markdown, HTML, Liquid, YAML, TOML, JSON, CSS, JavaScript, and plain text. It MUST support save, undo/redo, find/replace in the active file, and reliable handling of UTF-8, Unicode paths, and existing line endings. Writes MUST be atomic and MUST NOT corrupt files on interruption.
  *Acceptance:* Edit files of each type, save, and compare output; interrupted saves never leave a truncated source file.

- **AUT-06 · MVP · Media and asset management.**
  The app MUST import images and other static assets by file picker or drag-and-drop into the project's configured content tree (or an existing asset folder), copy rather than move originals, avoid silent filename collisions, and insert references with the correct relative path into the active page. It MUST support editing alt text and previewing common image formats. Asset optimization or resizing is not required in the MVP and, when added, MUST never overwrite originals without confirmation.
  *Acceptance:* Import an image, insert it into a Markdown page, build, and verify the asset is copied to the output and the link resolves.

- **AUT-07 · MVP · Guided site identity, navigation, and design settings for managed templates.**
  For managed projects using a supported starter theme, the app MUST provide forms for site title/description, logo/favicon, primary colors and typography, footer/social links, and navigation entries. These controls MUST write ordinary `_data/` files and template CSS/HTML, not a proprietary theme format. For observed or incompatible projects, the app MUST open the relevant source files instead. The UI MUST always provide an **Edit source** path.
  *Acceptance:* Change identity and navigation settings, confirm files are standard Bouze inputs, rebuild, and verify the site still builds after all app-owned state is removed.

- **AUT-08 · MVP · Structured sections for managed starter templates.**
  For managed projects whose theme manifest defines page sections (for example hero, features/services, gallery, testimonial, call to action, contact, and rich-text blocks), the app MUST let authors add, remove, reorder, and fill those sections. Section values MUST serialize to ordinary front matter or data consumed by the template layouts; they MUST NOT live only in an app database. The editor MUST NOT write arbitrary generated DOM into Liquid layouts. If external edits or custom content make a page incompatible with the schema, the app MUST mark that page code-only without overwriting it. Structured sections MUST be optional: every managed page remains editable as Markdown/source.
  *Acceptance:* Build a structured page with a stock Bouze binary; add, reorder, and remove sections and verify only canonical project files change; make an external custom edit and confirm the page switches to source mode intact.

- **AUT-09 · MVP · Draft and scheduled content status.**
  The app MUST surface `draft` and future-dated status in the content browser and editor, and make clear whether the current preview includes drafts/future content. A page MUST be creatable as a draft and later switched to published without editing raw YAML.
  *Acceptance:* A draft page is visible in draft preview but excluded from the production build; the state is unambiguous in both views.

### 7.3 Preview, build, and diagnostics

- **BLD-01 · MVP · Automatic live preview from real Bouze builds.**
  While a project is open, the app MUST watch effective source inputs and the active workflow file (even when it is outside the source tree), debounce changes, run Bouze into an app-managed staging output directory, and serve the latest successful output on a local HTTP address with automatic browser refresh. Watchers MUST exclude generated output, dependencies, version-control data, and app state. Rebuilds MUST use the same source, config, custom directories, and optional workflow path as a production build, and preview MUST always pass `-s <project>` and `-o <staging>` so a configured `site.output` cannot redirect preview writes. On failure, the app MUST keep serving the last successful build and MUST NOT show partial output as complete. Preview MUST inject any live-reload client only into HTML HTTP responses, never modifying generated files; if injection is blocked or disabled, manual refresh MUST still work. Preview routing MUST reproduce clean directory URLs, trailing-slash redirects, `index.html` resolution, and custom `404.html` behavior. Preview MUST also honor Bouze's two subpath hosting patterns: for nested content folders, it MUST preserve the output's nested path and open the preview at that path; for `site.url` containing a path with `base-path: true` on the links step, it MUST mount the output root under that path. In both cases, links, assets, clean URLs, and 404s MUST resolve consistently with the production build.
  *Acceptance:* Edit a page and observe the preview refresh; introduce a syntax error and confirm the previous preview remains while diagnostics appear; fix it and confirm recovery; verify generated files contain no reload code and configured output is untouched by preview; verify both Bouze subpath patterns at their public URLs in preview and exported output.

- **BLD-02 · MVP · Draft vs production preview parity.**
  Preview MUST default to including drafts and future-dated pages, matching `bouze serve`, and MUST offer a clearly labeled toggle for production-equivalent preview (`--no-drafts` behavior). The user MUST always know which mode is active. Preview MUST support common viewport widths for responsive checking (the exact presets are a design choice). The app SHOULD expose explicit build-date (`--date`) and parallelism (`--parallelism`) controls for scheduled-content previews and diagnostics without rewriting project configuration.
  *Acceptance:* Toggle modes and verify draft/future pages appear/disappear consistently with the corresponding Bouze CLI flags; viewport switching does not change build output; overrides apply only to the requested build.

- **BLD-03 · MVP · Build scheduling and process safety.**
  The app MUST run at most one Bouze build per project at a time, coalesce rapid edits, cancel or supersede outdated work, and never allow two processes to write the same preview directory concurrently. Builds MUST NOT block the UI. Closing a project or the app MUST terminate its child build processes and clean up stale locks.
  *Acceptance:* Make rapid consecutive edits; only the latest state is published; closing the project leaves no orphaned build process or corrupt preview.

- **BLD-04 · MVP · Explicit production build with safe output publishing.**
  The app MUST provide a **Build for production** action that runs Bouze into a fresh, empty app-managed staging directory outside Bouze's source inputs, excludes drafts and future-dated pages by default, and publishes the staged files to the configured output directory only after the build succeeds. Before building, it SHOULD show a non-blocking production-readiness summary (for example, drafts/future pages excluded, validation steps not configured). It MUST report the resolved output path, result, step summary if available, and elapsed time.
  The app MUST track the paths generated by its own successful production builds in machine-local app state (Section 8.5). Because passing `-o` disables Bouze's built-in configured-output scan exclusion, the app MUST detect when the active workflow's `inputs` patterns would include an existing output directory located inside the source tree, and MUST block the build with actionable exclusion guidance until the workflow avoids that overlap. Before publishing, it MUST detect any current build path that would overwrite an unmanaged file in the configured output and require explicit confirmation or block the publish. After publishing, files in the configured output are classified as current build output, previously generated by the app, or unmanaged/external. Cleanup MUST be an explicit action with a preview and MUST remove only paths confirmed as previously generated by the app and absent from the current build; it MUST NEVER delete unmanaged files. If no prior build record exists, the app MUST report existing files as unmanaged and MUST NOT infer that they are stale or offer deletion based on inference alone. The app MUST NOT delete an arbitrary configured output directory without confirmation, and MUST refuse unsafe targets such as the project root or a parent of the source tree.
  *Acceptance:* Publish to a directory containing a tracked stale file from a prior app build and an unrelated user file: only the tracked stale file is offered for cleanup and removed after confirmation; the user file is reported and preserved. A fresh output with no build record offers no inferred deletion. A current output path colliding with an unmanaged file is not silently overwritten. A custom workflow with broad inputs such as `**/*` and an output directory inside the source tree is detected and blocked with exclusion guidance; staging outside the source tree is never ingested; unsafe targets are rejected.

- **BLD-05 · MVP · Build diagnostics and logs.**
  The app MUST capture the Bouze command, exit code, stdout, and stderr. Non-zero exits MUST always be presented as failures. It MUST parse Bouze's `error: ` lines and known file-path references on a best-effort, version-aware basis, list them in a diagnostics panel, and open the referenced source file/line when safe. Parsing failures MUST fall back to the complete raw log. Validation steps (`check-markdown`, `check-code`, `check-links`) configured in the workflow MUST surface through the same pipeline.
  *Acceptance:* Trigger a workflow validation error, missing layout, invalid front matter, and broken link; each appears as a failure with a useful file reference where Bouze provides one, and the raw log remains available.

- **BLD-06 · V1 · Guided Bouze feature recipes.**
  The app SHOULD offer guided, additive recipes for common built-in Bouze capabilities: enable link/code/Markdown checks, site search (`headings` + `minisearch`), redirects, sitemap/robots, feeds, syntax highlighting, and taxonomies. Each recipe MUST explain the effect, show the exact files and workflow changes it will create or modify, require confirmation, preserve unrelated configuration, validate the resulting workflow, and rebuild. All `steps` additions, wiring changes, diffs, and validation MUST go through the single workflow mutation layer defined in CFG-03; recipes own the explanation, orchestration, and non-workflow files and MUST NOT implement a separate YAML writer. Recipes MUST use only documented Bouze steps and MUST be safe to decline or undo.
  *Acceptance:* Apply each recipe to a minimal project and a project with an explicit custom workflow; both resulting projects build with stock Bouze, cancelling changes nothing, and recipe workflow changes produce the same reviewable diff and validation path as CFG-03 manual edits.

- **BLD-07 · V1 · Missing-page explainer.**
  When a page exists in source but does not appear in preview, the app SHOULD explain likely causes with evidence: `draft`, future-dated `date`, `permalink: false`, unmatched `inputs`/`match`, missing `needs` wiring, or a failed build. Conclusions MUST be labelled advisory; the effective workflow and built output remain authoritative.
  *Acceptance:* Hide a page via `draft`, future date, `permalink: false`, and an unmatched `inputs` rule; each case points to the correct cause or clearly reports uncertainty.

### 7.4 Configuration and workflow

- **CFG-01 · V1 · Site and Markdown settings editor.**
  The app MUST edit documented `site` and `markdown` settings through validated forms and allow raw YAML editing of the active config file. It MUST show resolved source/data/includes/output paths and the configured site URL/publication base path, protect against unsafe output locations (such as the project root, a parent of the source tree, or a directory that would be scanned as source), and write only schema-valid Bouze keys. Changing directories MUST require confirmation and show affected files. Accepted-but-inert keys (such as `site.theme`, `site.shortcodes`, and `site.locales` in Bouze 0.2.0) MUST NOT be presented as working features; if present, the app SHOULD label them as having no documented effect in the selected Bouze version.
  *Acceptance:* Edit every documented setting, save, validate, and build; invalid config shows a specific error and is not silently rewritten; custom folder settings survive a round trip.

- **CFG-02 · V1 · Effective workflow view.**
  The app MUST display the resolved workflow for the project, using `bouze --print-workflow` when available (with the active config/custom workflow path) and a version-aware fallback view when not available, merging source step metadata such as `enabled: false` and source positions for display. It MUST show steps, their `uses` types, `inputs`, `needs`, `match`, and `enabled` state, visualize dependencies as a DAG, provide an accessible list/table alternative, and open a source-defined step's YAML on selection. The view MUST be refreshable and MUST clearly distinguish a default inferred workflow from an explicit one. Printed workflow output is inspection-only and MUST NOT be used to overwrite or round-trip configuration; it may omit top-level `site`/`markdown` settings and disabled flags.
  *Acceptance:* Open a project with no config and a project with custom steps; the view matches the effective workflow and updates after config changes; no config file is written by viewing it.

- **CFG-03 · V1 · Workflow editing.**
  This requirement is the single owner for mutations to `steps` and workflow wiring; guided recipes in BLD-06 MUST delegate workflow diffs, validation, and undo to this layer. The app SHOULD support editing `steps` in `bouze.yml` through raw YAML and guided wiring for documented built-in steps. It MUST validate step names, known `uses` values, `needs` references, and cycles before or immediately after applying changes, and MUST explain missing wiring (for example, generated search files not connected to `write`). When a project uses the inferred default workflow, the app SHOULD offer to materialize it as an explicit `steps:` block only after showing a diff; it MUST NEVER overwrite existing `site`/`markdown` sections, comments, or disabled flags or treat printed workflow output as a lossless replacement. The app MUST NOT generate undocumented features such as shell-command execution steps.
  *Acceptance:* Add a step, break a dependency, introduce a cycle, and fix it; each state is explained accurately and valid changes build; materializing an inferred workflow preserves all existing configuration and is shown as a reviewable diff; a BLD-06 recipe workflow change uses the same reviewable diff and validation path.

### 7.5 Export and publishing

- **PUB-01 · MVP · Export the built static site.**
  The app MUST produce a clean production build in fresh staging (or reuse a verified clean production build), then copy the result to a user-chosen folder and optionally create a ZIP archive, reporting the destination, file count, and size. Export MUST NOT include drafts, future-dated pages, obsolete generated files, app state, or source-only files, and MUST NOT require network access. The app MUST also provide **Reveal output** and **Preview exported site** actions, where preview serves the exported folder over a local HTTP server rather than relying on `file://` navigation.
  *Acceptance:* Export a built site to a folder and ZIP; verify no stale files, drafts, or app artifacts are present; serve the export from a plain static server and verify navigation/assets/404 work.

- **PUB-02 · V1 · GitHub Pages deployment handoff.**
  The app SHOULD generate a reviewable GitHub Actions workflow modeled on Bouze's documented GitHub Pages recipe (install a pinned Bouze release, build with `--plain`, upload the output; use full Git history when the `git` step needs it) and, where Git is configured, offer explicit commit and push actions. It MUST show the repository, branch, configured base path/URL, and exact files or workflow changes involved, use the user's Git credential helper or OS credential storage, and never embed tokens in the project or logs. It MUST NOT push, create workflows, or change repository settings without confirmation; preview or save MUST NEVER trigger a deployment.
  *Acceptance:* On a disposable repository, including a project site hosted under a subpath, generate and review the workflow, deploy through CI, verify the published URL, links, and assets match `site.url` and the configured base path, and verify no credentials are written into project files or output.

- **PUB-03 · Later · Additional deployment providers.**
  Netlify, Cloudflare Pages, and generic static-host uploads MAY be added after the local export and GitHub Pages flows prove reliable.
  *Acceptance:* Before a provider is enabled, its integration demonstrates explicit preview, credential handling, and verified deployment on a disposable site.

### 7.6 Developer workbench (V1)

- **DEV-01 · V1 · Project-wide search and command palette.**
  The app SHOULD provide fast text and filename search across the project and a command palette for navigation and common actions (open page, rebuild, show workflow, open diagnostics, build for production).
  *Acceptance:* Find a page by filename and title, open it, and run build, workflow, and diagnostics actions from the palette using the keyboard.

- **DEV-02 · V1 · Git awareness and explicit commits.**
  When the project is in a Git repository, the app SHOULD show branch, changed files, and a diff view, and allow staging and committing with a user-authored message. It MUST NOT automatically commit, push, amend, reset, or discard changes. Generated preview output and other app artifacts MUST remain untracked or ignored.
  *Acceptance:* Modify a page, view its diff, stage and commit it with an explicit message; verify that edits and builds never trigger automatic commits or pushes.

- **DEV-03 · V1 · Enhanced workspace.**
  The app SHOULD support multiple editor tabs, remembered layout per project, a diagnostics/problems list, and jumping from diagnostics to the corresponding source.
  *Acceptance:* Reopen a project and restore multiple tabs and layout; selecting a diagnostic opens the relevant source.

- **DEV-04 · V1 · Page and scope inspector.**
  The app SHOULD show a page's merged metadata layers (front matter, folder data chain, site data, settings, layout fallback), resolved layout chain, and inherited keys, labelling Liquid- or pagination-dependent values as unresolved rather than guessing.
  *Acceptance:* On a fixture where page front matter overrides folder/site data, the inspector shows each layer and labels a Liquid-computed value as unresolved.

- **DEV-05 · V1 · Advisory validation and source navigation.**
  The app SHOULD validate the detected Bouze version's documented configuration schema, statically resolvable `frontmatter.require` keys, and literal layout/include references, reporting warnings with file/line locations. Warnings MUST NOT block saving or builds, and the real Bouze build remains authoritative. It SHOULD also provide go-to-file for referenced layouts, includes, data files, and links, plus completion for documented config keys, layouts, includes, data roots, collections, and tags where deterministic.
  *Acceptance:* Introduce an unknown config key, a missing literal layout, and an unmet `frontmatter.require` key; warnings appear with line references without blocking saves or builds.

- **DEV-06 · V1 · Plugins.**
  A person SHOULD be able to install themes, snippets, site starters, recipes, help topics and scripts from a local ZIP file or folder, after seeing what they contain, and turn off, update or remove them. Plugins MUST be kept outside the site, a site MUST NOT be able to install one, a plugin's starter MUST use only Bouze's own steps, a recipe MUST be reviewed before it changes a site and MUST NOT replace a file, and a plugin that cannot be read MUST NOT stop the app from starting. Scripts MUST NOT be able to open files, use the network or start programs, MUST be stopped when they take too long or use too much memory, and MUST change text only when the person uses them, as a step that Undo takes back. What scripts can read MUST be shown before they are installed. Someone who writes a plugin SHOULD be able to reload it from its folder and copy its errors. The design, including later parts, is in [plugin-design.md](plugin-design.md).
  *Acceptance:* Install a plugin with a theme and one with snippets, use both, then remove them; the app returns to its own theme and the site's files have only the text the person inserted. A ZIP file with a path outside its folder is refused before anything is written, and so is a starter with a `run` step. A site made from a plugin's starter still builds after the plugin is removed. A script with an endless loop is stopped while the app keeps working, and the text stays as it was.

- **DEV-07 · V1 · Server for AI agents.**
  A separate program without a window SHOULD let an AI agent build a site through the Model Context Protocol: start one from a starter, read and change files and settings, move pages, add media and recipes, look for mistakes, and build. It MUST work only inside the one folder given when it starts, and MUST refuse paths and links that lead out of it. It MUST NOT replace a file that the agent did not name a current revision of, and a deleted page MUST be kept where a person can get it back. It MUST NOT save or run a workflow that starts programs or reaches outside the site, unless the person who starts the server allows it. It MUST NOT publish, commit or push.
  *Acceptance:* An MCP client starts the program, makes a site, adds pages and an image, gets the file and line of a build error, corrects it and builds. Paths with `..`, full paths and links are refused, and so is a change to a file that was saved by someone else after the agent read it.

## 8. Bouze integration contract

### 8.1 What Bouze provides

Bouze is a single native executable with a file-based project model and a CLI. The relevant documented capabilities are:

- **Commands:** `bouze [build]`, `bouze serve`, `help`, `version`, plus `--source`, `--output`, `--workflow`, `--print-workflow`, `--drafts`/`--no-drafts`, `--date`, `--parallelism`, and server host/port flags. Errors go to stderr prefixed with `error: ` and exit with code `1`.
- **Project conventions:** `_content/` for pages and static assets, `_data/` for site data, `_includes/` for layouts and partials, `_site/` as default output, and optional `bouze.yml` or `douze.yml`. Directory names and output are configurable.
- **Content and templating:** YAML or TOML front matter, Markdown with GFM plus alerts/asides/tabs/footnotes/math/Mermaid/Graphviz/charts, Liquid templates and layout chains, folder data cascade, collections, taxonomies, pagination, navigation/sidebar filters, feeds, search, redirects, sitemap/robots, and syntax highlighting.
- **Workflow:** an inferred default workflow or an explicit DAG of 19 documented built-in steps: `data`, `frontmatter`, `git`, `permalink`, `collect`, `paginate`, `liquid`, `check-markdown`, `markdown`, `headings`, `check-code`, `highlight`, `layout`, `links`, `redirects`, `check-links`, `minisearch`, `sitemap`, and `write`.
- **Build behavior:** clean in-memory builds (no incremental disk cache), parallel step execution, and output writing from the `write` step.

### 8.2 What Site Crafter must own

Bouze deliberately does not provide the desktop experience. Site Crafter MUST implement:

| Need | Why Bouze does not cover it | Site Crafter responsibility |
| --- | --- | --- |
| File watching and automatic rebuild | `bouze serve` runs one build and then serves static files; there is no watcher | Debounce input changes, schedule builds, coalesce/cancel work |
| Live reload and preview routing | Built-in server has no reload channel or app integration | Local HTTP preview server, reload notification, clean-URL/404, and base-path handling |
| Staging and last-good preview | Bouze writes directly to its output and does not clean stale files | Build into isolated app-managed staging; publish only successful output; track generated paths for safe cleanup |
| Page/metadata UI | Bouze only reads files | Forms that preserve unknown metadata and fall back to source |
| Safe authoring operations | Bouze has no refactoring or undo layer | Move/rename link checks, optional redirects, confirmations, recovery |
| Bouze runtime management | User must install and version the executable | Ship a pinned tested runtime per platform, allow local selection and version display; verified downloads/updates in V1 |
| Templates, structured sections, and design controls | Bouze has no theme manifest or visual editor | Maintain stock-Bouze template packs plus project-scoped manifests under `.bouze/site-crafter/`; structured forms write ordinary front matter/data/layout/CSS files |
| Diagnostics presentation | Errors are text on stderr | Capture, parse best-effort, link to sources, show raw logs |
| Advisory validation | Bouze reports fail-fast build errors as text and front matter is open-ended | Versioned, non-blocking static checks for documented config, required keys, and literal layout/include references; the build stays authoritative |
| Deployment/export | Bouze outputs a local folder only | Clean export, reveal, and explicit CI/deploy handoff |

### 8.3 Integration constraints and rules

1. **Integrate through documented CLI behavior.** Ship a version-aware adapter around `bouze` and use documented commands and flags. Do not depend on internal APIs or fork Bouze. Invoke executables directly with argument arrays, never through shell interpolation.
2. **Do not use undocumented or inert features.** In Bouze 0.2.0, `site.theme`, `site.shortcodes`, and `site.locales` are accepted by configuration parsing but have no documented behavior, and the source parses `run:` step fields without executing them. Site Crafter MUST NOT build user-facing features on these keys or generate `run:` steps.
3. **Respect the closed configuration schema and open front matter.** `bouze.yml` rejects unknown top-level and nested keys, while front matter keys are open-ended and preserved by Bouze. The app must be strict for configuration and conservative/preserving for metadata.
4. **Assume full builds, not incremental builds.** `--no-cache` is accepted as a no-op and Bouze always runs clean builds. Performance work belongs in scheduling, cancellation, UI responsiveness, and avoiding redundant builds—not in assuming an incremental API.
5. **Own stale-file handling.** Bouze's `write` upserts files and leaves obsolete output behind. Build into fresh isolated staging outside source inputs, publish only successful output, track app-generated paths, and make stale-file cleanup an explicit, previewed action limited to previously generated paths; never infer deletion for unmanaged files.
6. **Keep app state outside source scanning.** Bouze's source walker already skips `.git`, `.bouze`, `.douze`, and `node_modules`, and it skips the configured output directory for a normal build without `-o`. When an explicit `-o` is used, that output exclusion is not applied, so preview and production staging output must live in one of the always-skipped directories or outside the source tree. The app must also detect workflows whose `inputs` patterns would ingest an existing output directory inside the source tree and block those builds until the overlap is excluded. Use such a location or OS user data for app-owned artifacts; never put app metadata in `_content`, `_data`, or `_includes`.
7. **No plugin fiction.** Bouze exposes 19 documented built-in steps and no documented custom-step/plugin API. Site Crafter features MUST be composed from those steps, ordinary project files, and app-side orchestration.
8. **Version compatibility is explicit.** Verify `bouze --version`, test against each supported release, show an incompatibility warning for untested versions, and degrade log parsing gracefully to raw output.
9. **Respect Bouze's license.** Bouze is MIT-licensed; any bundled or downloaded runtime must retain attribution and license notices.
10. **Treat `--print-workflow` as inspection, not round-trip.** Its printed form is a compact view of the resolved steps and may omit top-level `site`/`markdown` settings and disabled flags. Use it for visualization and comparison; edits always go through the source YAML and revalidation.

### 8.4 Feature-to-Bouze capability map

| Site Crafter surface | Bouze capability used |
| --- | --- |
| Starter templates | Plain project conventions, layouts, Markdown, Liquid, folder/site data, optional `bouze.yml` |
| Structured page sections (managed themes) | Theme layouts plus YAML front matter/data; a project-scoped manifest under `.bouze/site-crafter/` describes editable sections and fields |
| Metadata forms and page types | YAML/TOML front matter, folder data cascade, collections, taxonomies, drafts/future dates |
| Markdown authoring aids | Bouze Markdown extensions and code-fence metadata; real preview for fidelity |
| Branding and navigation settings | `_data/site.yml`, `_data/sidebar.yml`, Liquid `nav_*` filters, ordinary CSS/layout files |
| Media library | Static asset pass-through from the content tree; relative link rewriting through `collect` |
| Live preview and production build | `bouze build` behavior and `bouze serve` routing semantics, configured source/output, drafts, `--print-workflow` |
| Diagnostics | exit codes and `error:` diagnostics from frontmatter, workflow, Liquid, markdown, layout, and validation steps |
| Guided recipes | Documented built-in steps: checks, headings, highlight, links, redirects, minisearch, sitemap, feeds via Liquid filters |
| Workflow view/editor | Default workflow inference and explicit `steps` DAG in `bouze.yml` |
| Export and deployment | Built output folder from `write`; deployment is entirely app-side and explicit |

### 8.5 Application preferences and storage layout

These rules elaborate PRJ-03 and PRJ-06. Site Crafter MUST keep the following categories separate so preferences are shared across projects, project metadata can travel, and no app state is required to build a site.

| Category | Examples | Location | Travels with site? |
| --- | --- | --- | --- |
| App-global preferences | UI theme (system/light/dark), editor theme/font, default starter template, default preview settings, update channel, telemetry consent, Bouze verification policy | OS user configuration directory as a small versioned `preferences.json` (or TOML): Windows `%APPDATA%\SiteCrafter\`; macOS `~/Library/Application Support/SiteCrafter/`; Linux `${XDG_CONFIG_HOME:-~/.config}/site-crafter/` | No |
| Machine-local app state and caches | Recent projects, last project, window/workspace layout, per-project workspace state keyed by canonical project path, recovery buffers, local save history, downloaded Bouze runtimes, preview staging/caches, logs | OS local app-data/cache directories: Windows `%LOCALAPPDATA%\SiteCrafter\`; macOS `~/Library/Application Support/SiteCrafter/` (data) and `~/Library/Caches/SiteCrafter/` (cache); Linux `${XDG_DATA_HOME:-~/.local/share}/site-crafter/` and `${XDG_CACHE_HOME:-~/.cache}/site-crafter/` | No |
| Project-scoped app metadata | Managed theme manifest, structured-section schema binding, project-specific editor/preview state that should follow the project | `<project>/.bouze/site-crafter/` (Bouze always skips `.bouze/`) | Yes, if the directory is copied |
| Site content and configuration | Layouts, applied theme files, CSS/assets, `_data/`, pages, `bouze.yml`/`douze.yml` | Project source tree in the directories Bouze reads | Yes; required |

**Storage rules**

1. **Use platform application-data APIs**, not the current working directory, install directory, or repository root, for app-global and machine-local app state. Creating or moving projects MUST NOT change app-global preferences.
2. **Separate preferences from volatile state.** `preferences.json` contains only user/app settings. Recent projects, window layout, recovery buffers, history, and caches MUST NOT overwrite preferences. Preference writes MUST be atomic and schema-versioned.
3. **Keep UI preferences app-global; keep site choices project-scoped.** UI theme, editor theme/font, the default starter template for new projects, and preview defaults belong in `preferences.json`. A site's applied theme ID and structured-section binding belong in `<project>/.bouze/site-crafter/`; content directories, Markdown options, workflow, and site data belong in ordinary Bouze source files (`bouze.yml`/`douze.yml`, `_data/`, `_includes/`, CSS/assets), never in app preferences.
4. **Theme assets are not preferences.** Built-in starter themes/templates ship as read-only application resources. User-imported theme/template packs, when supported later, live in the app's user data directory (for example `<app-data>/templates/`). Applying a theme writes ordinary Bouze files into the project and records its manifest under `<project>/.bouze/site-crafter/`; a project MUST build without the app theme library or manifest.
5. **Project metadata has an explicit fallback.** If `<project>/.bouze/site-crafter/` is missing, corrupt, or incompatible, the project MUST open in observed/source-editable mode without reconstructing or overwriting files from an app database. App metadata MUST NOT live in `_content/`, `_data/`, or `_includes/`, and no SQLite database is required per project. SQLite MAY be used only for app-owned caches, history, or indexes in the app-data locations above.
6. **Secrets are separate.** Publishing tokens, Git credentials, and other secrets MUST be stored in the OS credential manager/keychain and MUST NOT appear in preferences, project metadata, logs, or caches.

Deleting app-global or machine-local app data MUST leave every site buildable. Deleting `<project>/.bouze/site-crafter/` MUST return the project to observed/source-editable mode while preserving all website content.

## 9. Non-functional requirements

- **NFR-01 · Platform support aligned with Bouze (MVP).** Site Crafter's platform contract MUST stay within Bouze's published native targets: Windows x64, macOS Apple silicon, and Linux x64/ARM64. The app MUST NOT claim native support where the required Bouze runtime has no compatible release (for example, Bouze 0.2.0 has no macOS Intel or Windows ARM64 build). The release sequence across these targets is an open question (Section 12). System requirements and emulation caveats MUST be documented at release.
- **NFR-02 · Performance (MVP).** On a documented reference machine (4-core CPU, 16 GB RAM, SSD; exact platform recorded per release) and a versioned 500-page Bouze reference fixture with layouts, collections, Markdown extensions, and highlighting, with a 300 ms input debounce, the p95 time from saving a single page to a refreshed preview MUST be at most 3 seconds (excluding first build). The UI MUST remain responsive during builds, and builds of projects with 5,000+ pages MUST remain cancellable and show progress. Targets: cold app launch 3 seconds; project open and indexing 3 seconds for 5,000 source files; build start within 300 ms after debounce expires.
- **NFR-03 · Data integrity (MVP).** All source writes MUST be atomic. Form/toolbar edits MUST round-trip unknown metadata, Liquid, raw HTML, Markdown extensions, UTF-8 content, Unicode paths, and line endings without loss. Deletions and destructive cleanup MUST be explicit. Preview or app state corruption MUST never damage source files.
- **NFR-04 · Accessibility (MVP).** The app UI MUST meet WCAG 2.2 AA: keyboard access to every action, visible focus, adequate contrast, screen-reader labels, scalable text, and reduced-motion support. The preview is the user's site and is evaluated separately by the app's template quality bar.
- **NFR-05 · Security and privacy (MVP).** Core authoring, preview, build, and export MUST work offline with no account and no telemetry by default. Any optional telemetry MUST be opt-in, exclude site content, filenames, paths, URLs, project names, and secrets, and allow withdrawal. The preview server MUST bind to localhost by default and require explicit confirmation before non-loopback exposure. Preview content MUST run in an isolated view, with no access to native app APIs or arbitrary local files, and external links MUST be clearly external. Published/exported output MUST contain no Site Crafter scripts or trackers; any live-reload client is injected only into preview HTTP responses. Bouze downloads MUST come only from the official release source and pass checksum verification. Tokens, if later supported, MUST use OS credential storage and never enter project files or logs.
- **NFR-06 · Reliability (MVP).** External edits, invalid config, missing runtime, port conflicts, disk-full/permission errors, and crashes MUST produce recoverable states and clear messages. No orphaned child processes or stale locks may remain after closing a project. Starting the app again must offer recovery for unsaved work.
- **NFR-07 · Compatibility and maintainability (MVP).** The Bouze adapter MUST be isolated behind a version-aware boundary with contract fixtures for each supported Bouze version, including CLI flags, exit codes, error lines, and `--print-workflow`. Unsupported versions MUST remain usable in raw/source mode when builds work.
- **NFR-08 · Diagnostics and support (V1).** The app SHOULD export a redacted diagnostics bundle containing app version, Bouze version, platform, and recent build logs, with site content excluded unless the user explicitly includes it.

### 9.1 NFR measurement and audit methods

| Area | Required verification before release |
| --- | --- |
| Performance (NFR-02) | Automated benchmark on the versioned reference fixture and documented reference machine; 300 ms debounce included in save-to-preview timing; report p50 and p95 over at least 20 runs. |
| Data integrity (NFR-03) | Fixture-based round-trip suite (YAML/TOML, Liquid, Markdown extensions, encodings, line endings), atomic-save fault injection, and crash-recovery tests. |
| Accessibility (NFR-04) | Automated accessibility checks plus manual keyboard and screen-reader audit (NVDA on Windows, VoiceOver on macOS) of primary authoring flows before each release. |
| Security and privacy (NFR-05) | Threat-model review, preview-isolation tests, network-capture check with telemetry off, checksum tests for any runtime download, and credential-storage tests. |
| Reliability, compatibility, and platform (NFR-01, NFR-06, NFR-07) | Smoke tests on every supported release artifact; contract fixture suite against each supported Bouze version; process-cleanup, port-conflict, and disk-error tests. |

## 10. Success measures

These are initial product targets to validate after release.

**Measurement method.** Activation and retention targets rely only on opt-in usage analytics with informed consent and data minimization (event type, timestamp, app version, platform; no site content, filenames, paths, URLs, project names, or secrets) or on an explicitly consenting beta cohort. Report sample size; when the opted-in sample is too small, treat these as research hypotheses rather than release gates. Reliability, fidelity, and performance targets are measured on versioned reference fixtures and local test harnesses without telemetry.

- **Activation:** at least 80% of new users create or edit a page and see a successful preview in their first session; median time from launch to first preview with a starter template is under 10 minutes (measured through opt-in analytics or a consenting beta study).
- **Core loop reliability:** at least 99% of single-file edits in reference projects result in an automatic preview update with no manual rebuild or app restart (measured on reference fixtures and test harnesses).
- **Fidelity:** zero critical defects where form/toolbar edits silently lose or corrupt source content; exported/previewed sites match a stock `bouze` build (measured by the round-trip suite and stock-Bouze output comparison).
- **Performance:** save-to-preview p95 within the NFR-02 budget on the reference fixture and machine.
- **Retention signal:** at least 40% of activated users return within 30 days to edit or build a site (measured among the opted-in cohort and reported with sample size; not a release gate when the sample is insufficient).


## 11. Risks and mitigations

| Risk | Impact | Mitigation |
| --- | --- | --- |
| Rich editing or structured forms damage Liquid, HTML, or custom Markdown | High — loss of user work and trust | Protected source blocks, ownership modes, lossless round-trip tests, source fallback, real Bouze preview, never normalize untouched content |
| Bouze is pre-1.0 and its CLI/config/error text evolves | Medium — adapter breakage or misleading diagnostics | Version detection, supported-version matrix, contract fixtures, graceful raw-log fallback, avoid undocumented features |
| Full rebuilds become slow on large sites | Medium — poor authoring feel | Debounce, coalesce, cancel, optimistic progress, performance fixture; do not promise incremental behavior |
| Template/design and manifest maintenance grows unbounded | Medium — slow delivery, schema drift | Keep a small curated template set; templates are stock Bouze files; version manifests with their templates; design/structured controls only for supported conventions |
| Structured section model feels restrictive or drifts after custom edits | Medium — author frustration, schema mismatch | Limit structured editing to managed themes, always allow Markdown/source editing, detect external/custom changes and switch incompatible pages to code-only |
| User config output overlaps source or important folders | High — data loss | Path validation, staged publishing, refuse unsafe cleanup targets, isolated preview directories, tracked stale-file cleanup preview |
| Previewing untrusted projects executes scripts | Medium — local security risk | Isolated preview webview, localhost binding, no native bridge, clear external-link handling |
| Two modes feel like two products | Medium — UX inconsistency | One project model, one editor shell, shared commands and preview; "Edit source" is a consistent escape hatch |
| Deployment scope expands before authoring core is solid | Medium — delayed MVP | Keep MVP to local build/export; GitHub Pages and other providers in V1/Later |
| Full MVP scope delays validation of the core loop | Medium — late discovery of integration problems | Build and pass the MVP-0 vertical slice first; keep settings/workflow editors and runtime downloads in V1 |

## 12. Assumptions and open questions

### Assumptions

- Users can install a desktop app and have a local folder where they may read/write their site; no admin privileges are assumed for normal use.
- Bundling Bouze is permitted under its MIT license; each app release pins and redistributes a tested binary.
- Bouze releases continue to publish native binaries and checksums on GitHub Releases.
- A useful starter site can be delivered with stock Bouze steps and ordinary HTML/CSS/Liquid; no fork is required.
- Initial UI language is English; content and file handling support Unicode.

### Open questions

1. **First-release platform set:** Should MVP ship all four Bouze targets at once, or start with Windows x64 and macOS Apple silicon and add Linux after validation?
2. **Deployment priority:** After GitHub Pages, which provider matters first (Netlify, Cloudflare Pages, generic SFTP), and is Git-based deployment preferred over direct uploads?
3. **Template scope:** Which starter templates are required for launch beyond one landing page, one blog, and one documentation site, and who owns their visual design QA? Which templates receive structured-section manifests in MVP?
4. **Multi-site repositories:** Should one window select one Bouze site root, or must MVP support switching between multiple sites inside a monorepo?

## Appendix A — Bouze baseline references

Reviewed for this document (Bouze [v0.2.0 release](https://github.com/sebastienros/bouze/releases/tag/v0.2.0), repository docs/source at `main@5394884`):

- [Bouze repository](https://github.com/sebastienros/bouze) and [documentation site](https://sebastienros.github.io/bouze/)
- [Getting started](https://github.com/sebastienros/bouze/blob/main/docs/_content/bouze/guide/getting-started.md), [project structure](https://github.com/sebastienros/bouze/blob/main/docs/_content/bouze/guide/project-structure.md), [workflows](https://github.com/sebastienros/bouze/blob/main/docs/_content/bouze/guide/workflows.md)
- [CLI reference](https://github.com/sebastienros/bouze/blob/main/docs/_content/bouze/reference/cli.md), [configuration](https://github.com/sebastienros/bouze/blob/main/docs/_content/bouze/reference/configuration.md), [template data](https://github.com/sebastienros/bouze/blob/main/docs/_content/bouze/reference/template-data.md)
- [Built-in steps](https://github.com/sebastienros/bouze/blob/main/docs/_content/bouze/reference/steps/index.md), [Markdown guide](https://github.com/sebastienros/bouze/blob/main/docs/_content/bouze/guide/markdown.md), [collections and taxonomies](https://github.com/sebastienros/bouze/blob/main/docs/_content/bouze/guide/collections.md), [layouts](https://github.com/sebastienros/bouze/blob/main/docs/_content/bouze/guide/layouts.md)
- Source inspection: `main.blood` (CLI), `serve.blood` (build-once static server), `workflow.blood` (config schema, default workflow), `steps/engine.blood` and `steps/write.blood` (build dispatch and output writing), `path_util.blood` (source scanning exclusions).
