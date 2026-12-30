# Site Crafter plugins: packs and scripts

| Field | Value |
| --- | --- |
| Status | All four milestones are built: themes, snippets, starters, recipes, help, scripts, and the tools for authors. |
| Date | 2026-12-29 |
| Scope | Packs (files and settings), and Lua scripts for commands, checks and suggestions |

## 1. Summary

A plugin is a folder or ZIP file with a `plugin.yml`. It can hold two kinds of things, and a single plugin may have both:

- A **pack** is files and settings: site starters, color themes, snippets, recipes and help topics. No plugin code runs.
- **Scripts** are small Lua functions that add commands, checks and suggestions to the editor. A script is given some text and returns a proposal. The app decides whether to act on it.

Four rules shape the rest of the design:

1. **The site never needs the plugin.** Whatever a plugin puts in a site is an ordinary Bouze file, and the site still builds after the plugin is removed.
2. **A script can't act by itself.** It has no way to open files, use the network or start programs. It returns a proposal, and the app checks it.
3. **Every change to a site is shown first** and can be taken back. An edit to the open file is an ordinary undo step.
4. **Opening a site never installs or runs a plugin.** Only the person at the computer installs one.

### Fit with the requirements

`requirements.md` rules out a plugin system *for Bouze* and plugin code inside Bouze (section 2, section 5, and rule 7 in section 8.3). This design stays within that: plugins extend the Site Crafter app, and sites use only documented Bouze steps. Principle 7, "no arbitrary project scripts", still holds because scripts come from the person's own app data, never from a site folder.

If this design is accepted, `requirements.md` needs a new requirement for plugins in the Later slice. "Template sharing" is already listed there.

### Not included

- Panels, windows or drawing by plugins
- Running outside programs, or using the network
- Scripts that read or write files, run on save, or take part in a build
- An online catalog, automatic updates, or plugins that depend on other plugins

## 2. What a plugin looks like

```text
better-writing/
  plugin.yml
  main.lua                 scripts, if there are any
  themes/harbor.yml
  starters/recipes-site/   a complete Bouze site
  files/recipe-card.html   files that a recipe copies
  help/repeated-words.md
```

```yaml
format: 1
id: better-writing
name: Better writing
version: 1.2.0
author: Sam Example
description: Finds repeated words and tidies headings.
app: ">=0.1.0"

themes:
  - id: harbor
    label: Harbor
    file: themes/harbor.yml

starters:
  - id: recipes-site
    label: Recipe collection
    description: A site for recipes, with tags and search.
    folder: starters/recipes-site

snippets:
  - id: recipe-card
    label: Recipe card
    detail: A card with a title and time
    icon: file
    in: [markdown]
    text: |
      {% render "recipe-card.html", title: "$1", minutes: $2 %}

recipes:
  - id: recipe-card
    label: Recipe cards
    description: Adds the include file that the snippet uses.
    note: Now add a card with Insert in Source.
    files:
      - from: files/recipe-card.html
        to: "{includes}/recipe-card.html"
    steps: [highlight]

help:
  - id: repeated-words
    title: Finding repeated words
    file: help/repeated-words.md

script: main.lua
commands:
  - id: title-case
    label: Title case the selection
    in: [markdown, html]
checks:
  - id: repeated-words
    label: Repeated words
    in: [markdown]
suggestions:
  - id: pages
    label: Page addresses
    in: [markdown]
    after: "]("
    needs: [pages]
```

**Rules for `plugin.yml`**

- `id` uses lowercase letters, digits and hyphens. It is also the folder name after installing. Everything the plugin adds is known inside the app as `plugin-id/item-id`, so two plugins can't clash.
- Unknown keys are errors, with the line number, as in the `bouze.yml` checks. A newer `format` than the app knows is refused with a message to update the app.
- Every path must stay inside the plugin folder. Absolute paths, `..`, links and Windows device names are refused.
- Everything a script offers must be listed here. The app can then show what a plugin does without running it.

## 3. Packs

| Part | Where it appears | Based on |
| --- | --- | --- |
| Themes | Appearance page, after the built-in eight | `serum.Tones`: 21 colors, once for light and once for dark |
| Starters | New site screen | `starter_create.blood` |
| Snippets | Insert panel and the suggestion list | The Insert panel's own actions |
| Recipes | Workflow page | `feature_recipes.blood`, with the same review step |
| Help | A "Plugins" group on the Help page, and in its search | `help.blood` |

**Themes** give all 21 colors for both light and dark. The app checks the contrast of text on its background. A theme that falls short can still be installed, with a warning.

**Starters** are copied as they are today, with the same checks on the destination folder. Plugin starters get no section forms in this version, because that requires a template manifest.

Bouze can run any program through a `run` step, and the app builds a site as soon as it opens. So a starter's `bouze.yml` is read strictly when the plugin is installed:

- Only Bouze's own steps are allowed, and only the settings a step can have.
- Folders and patterns may not lead out of the site.
- YAML that the plugin reader does not know, such as anchors and `{}` maps, is refused. That way nothing can hide in it.
- A second settings file, `douze.yml`, is refused.

Hidden files are left out, apart from `.gitignore`, `.nojekyll` and `.well-known`. Built pages are left out too.

**Snippets** are plain text. `$1`, `$2` and so on are the places to fill in, and `$0` is where the cursor ends up. In the first version the cursor goes to `$1` and the other marks are left out. Selected text goes into `$1`. A snippet of several lines gets lines of its own, and one asked for inside the page details goes below them. Moving between them with Tab can come later. `$$` writes a dollar sign.

**Recipes** can do two things: copy text files that don't exist yet, and add built-in steps to the workflow. `steps` names the kinds of step: `check-markdown`, `check-code`, `check-links`, `highlight`, `minisearch`, `redirects` or `sitemap`. The app's own recipe for that step puts it in its place, so a plugin has no say in the wiring. `{content}`, `{data}` and `{includes}` stand for the site's own folders. A recipe never overwrites a file. If the target exists, the review says so and that file is skipped. It can't write a settings file or a hidden one. The review shows the text of each new file, and Undo leaves a file that was changed since. Built-in recipes that need real logic, such as the sitemap one, stay in the app's code.

## 4. Scripts

Scripts are written in Lua 5.1 and run by `pkg/lua`, Blood's own interpreter. It is pure Blood, declares no capabilities, and leaves out `io`, `os`, `debug`, `package` and `load`. The app registers no functions of its own, so a script has nothing to call that could reach outside the interpreter.

`main.lua` returns one table. The names in it match the ids in `plugin.yml`, with hyphens written as underscores:

```lua
return {
  commands = {
    title_case = function(page)
      if page.selection == "" then
        return { message = "Select some text first." }
      end
      local text = string.gsub(page.selection, "(%a)([%w']*)", function(a, b)
        return string.upper(a) .. b
      end)
      return { replace = text }
    end,
  },

  checks = {
    repeated_words = function(page)
      local found, at = {}, 1
      while true do
        local first, last, a, b = string.find(page.text, "%f[%a](%a+)%s+(%a+)%f[%A]", at)
        if not first then return found end
        if string.lower(a) == string.lower(b) then
          found[#found + 1] = {
            first = first, last = last,
            message = "'" .. a .. "' is written twice.",
            fix = a,
          }
          at = last + 1
        else
          at = first + #a
        end
      end
    end,
  },

  suggestions = {
    pages = function(page)
      local out = {}
      for _, other in ipairs(page.site) do
        if string.find(string.lower(other.title), page.query, 1, true) then
          out[#out + 1] = { label = other.title, insert = other.url }
        end
      end
      return out
    end,
  },
}
```

### What a script is given

| Field | Meaning | Given to |
| --- | --- | --- |
| `path` | The open file, relative to the site | all |
| `language` | `markdown`, `html`, `css`, `yaml` and so on | all |
| `text` | The whole file as it is in the editor, saved or not | all |
| `selection`, `first`, `last` | The selected text and where it is | commands |
| `query`, `at` | The letters typed so far, in lowercase, and the cursor position | suggestions |
| `site` | A list of pages with `path`, `title`, `url` and `tags` | only with `needs: [pages]` |

Positions count bytes from 1 and include both ends, the way Lua's `string.find` reports them. An empty range at position `n` is `first = n, last = n - 1`.

### What a script may return

| Kind | Result |
| --- | --- |
| Command | `replace` (new text for the selection), or `edits` (a list of `first`, `last`, `text`), and optionally `message` |
| Check | A list of `first`, `last`, `message`, and optionally `fix` |
| Suggestion | A list of `label`, and optionally `insert` and `detail` |

A name the app doesn't know, such as `txt` for `text`, is an error, so typing mistakes don't go unnoticed. New text gets the line endings of the file. The app also rejects a result with positions outside the text, positions that split a character, edits that overlap, or text that isn't valid UTF-8. A rejected result changes nothing. Messages are shown as plain text and cut at 200 characters. A check may return up to 200 notes, and a suggestion up to 50 items.

### Where results go

- **Commands** appear in the command palette with the plugin's name beside them. The result becomes one `EditPlan`, applied through the same revision check as the app's own commands, so one Undo takes it back. If the file changed in the meantime, nothing is applied. They work in Source, where there is a selection of the text itself.
- **Checks** run after a pause in typing and add notes to the Checks list in the side panel, marked with the plugin's name. They never block saving or building. `fix` is offered as a button.
- **Suggestions** go into the existing suggestion list, after the app's own. `after` in `plugin.yml` says which characters must come before the word being typed, so the app doesn't run the script on every key. A suggestion without `after` runs only on Ctrl+Space.

### Limits

Each plugin has its own interpreter, so plugins can't see each other. Limits count interpreter steps, which makes them behave the same on slow and fast computers.

| Work | Steps | Longest pause seen | Memory |
| --- | --- | --- | --- |
| One suggestion | 250,000 | 5 ms with 1,900 pages | 16 MB |
| One check | 5,000,000 | 21 ms on a 100 KB page | 16 MB |
| One command | 10,000,000 | 43 ms, when stopped at the limit | 64 MB |

The pauses were measured in the app, with the plugin in `examples/plugins/better-writing` and one made to misbehave.

A script with a result that is refused, or with an error, is treated the same as one that reaches a limit. Reaching a limit stops that call, reports it once, and starts the plugin with a fresh interpreter next time. After three failures in a row in the same session, that one command, check or suggestion is switched off until the person turns it back on. Checks are skipped on files over 100 KB.

`page.site` is built once and reused until the site's pages change. Pages without an address are left out. Handing over and searching 1,000 pages took between 1.2 and 2.2 ms in the trial. Above 2,000 pages, suggestions that need the list run only on Ctrl+Space.

### The line of an error

`pkg/lua` gives a line for text that isn't valid Lua, but not for an error while a script runs. When a call fails, the app makes the same call once more with a copy of the script that sets a variable at the start of each line with a statement. If the copy fails with the same message, that variable is the last line that ran. The plugin's own script is never changed, and a failure takes about twice as long.

The line can be in a function that had just finished when the mistake happened further up, so the app calls it the last line that ran and not the line of the mistake.

### Trial results

Measured on this Windows ARM64 computer with the interpreter from Blood 0.0.26, using the three functions above:

| Test | Result |
| --- | --- |
| Start an interpreter and load a plugin | 0.4 ms |
| Title case command | 0.07 ms |
| Repeated words, 10 KB page | 1.7 ms |
| Repeated words, 100 KB page | 16 ms |
| Repeated words, 1 MB page | Stopped at 5 million steps, 43 ms |
| Suggest from 1,000 pages | 1.2 to 2.2 ms |
| Suggest from 5,000 pages | 6.1 to 9.2 ms, and stopped at 250,000 steps |
| Endless loop, including one that catches errors | Stopped, 4 ms per million steps |
| Using too much memory, endless recursion, a slow search pattern | Stopped within 7 ms |

These were standalone programs. In the app, the longest pauses are a little higher, as the table of limits shows. Several checks on a long page would add up to a pause people notice, so the app runs them one at a time, 50 ms apart, and shows the notes when all are done.

In the app, handing over 1,900 pages and searching them took 4.7 ms the first time and 3.1 to 3.5 ms for each letter after that. An endless check was stopped after 20 ms. Commands that loop forever, use too much memory, call themselves without end or use a slow search pattern were stopped within 43 ms, and the app kept working.

## 5. Installing and managing

A **Plugins** page joins the navigation, next to Appearance. It lists installed plugins with a switch for each, what each one adds, and buttons to remove it or open its folder. "Install" takes a ZIP file or a folder.

Installing goes like this:

1. The app reads the ZIP in memory with limits: 20 MB packed, 50 MB unpacked, 2,000 files. It refuses links, paths that leave the folder, and names that differ only in upper and lower case.
2. It checks `plugin.yml` and every file it names. Problems are listed, and nothing is installed.
3. A review screen shows the name, author, version and contents, then what the plugin can see, in plain words. For example: "Its scripts can read the page you are editing" and "Its scripts can read the titles and addresses of all your pages". It also says that the author's name isn't verified.
4. After Install, the files are written to a temporary folder and then moved into place, so a failure can't leave half a plugin.

An update is the same steps with a newer version. The review lists what changed, and points out anything new the scripts can see. A script is also started once, inside its limits, to see that it has every function that `plugin.yml` lists. The old version is kept until the new one is in place.

**Where things are kept**

```text
<app data>/plugins/better-writing/     the plugin's files
<app data>/plugins.json                which are on, what was allowed, and the folders to reload from
```

Scripts run only while they ask for no more than was allowed. If someone adds `needs: [pages]` to an installed plugin by hand, its scripts stop until the person agrees on the Plugins page.

Both are on this computer only. A site can also switch off a plugin's snippets, recipes and scripts for itself, which `plugins.json` records by the site's folder. Themes, starters and help belong to the whole app, so a site can't switch them off. A site folder never lists or contains plugins.

**Reloading** is for authors. When a plugin is installed from a folder, `plugins.json` keeps the folder's path, and the plugin gets a Reload button and a command in Search. Reload does the same checks as installing. It puts the new files in place at once, unless there are mistakes, the scripts ask to read more than was agreed, or a file that puts JavaScript in a site is new. Then the review screen opens and the installed version stays in use. The app never reads the folder by itself.

**Copy error** puts a plugin's mistakes, or what its script did wrong, on the clipboard. The text has the plugin's name and version, the app's version, which command, check or suggestion failed, the kind of file, and the script's line. The app adds nothing from the site: no text, no file names. A script's own error message can hold text from the page, so the help says to look before sending it.

**Removing** a plugin deletes its folder after asking. Files it added to sites stay. If its theme was in use, the app goes back to Crafter.

**When something breaks:** a plugin that can't be read is listed with the reason and stays off. A "Turn all plugins off" button is on the start screen as well as on the Plugins page, so a bad plugin can be stopped without opening a site.

## 6. Safety

| Risk | What the design does |
| --- | --- |
| A script tries to reach files, the network or programs | It has no function for it. The interpreter leaves those libraries out and the app adds none. |
| A script hangs or uses up memory | Step and memory limits, which a script can't catch |
| A script damages a page | It only proposes edits. The app checks them, and Undo takes them back. |
| A bug in the interpreter | It is written in Blood without unsafe code, but its authors call it early. Installing is only from files the person picks, and the version is pinned in `package.lock`. |
| A harmful ZIP | Size and path checks before anything is written |
| A starter or recipe adds unwanted JavaScript to a site | The review lists every file and marks those with scripts. It looks for the usual ways to add them, and can't judge whether the code is good. |
| A starter runs a program when its site is built | Its `bouze.yml` may only use Bouze's own steps, and is refused if any of it can't be read for certain |
| Private text leaks | Scripts have no network. A suggestion or command could still write text into a page that the person then publishes, so edits stay visible in the editor. |

## 7. Code layout

| Part | Place |
| --- | --- |
| Reading and checking `plugin.yml`, contents, versions | `packages/app/plugin_manifest.blood` |
| Starters, recipes and help topics | `packages/app/plugin_site.blood` |
| Reading the YAML that plugins use | `packages/app/plugin_yaml.blood` |
| Reading folders and ZIP files, with the limits | `packages/app/plugin_files.blood` |
| Install, update and remove | `packages/app/plugin_install.blood` |
| What a plugin's script offers and may read | `packages/app/plugin_script.blood` |
| Running scripts, limits, checking results | `packages/plugins` (`caps: []`, depends on `pkg/lua` and `sitecrafter.editor`) |
| Finding the line where a script failed | `packages/plugins/script_lines.blood` |
| Commands, notes and suggestions in the app | `apps/desktop/plugin_scripts_ui.blood` |
| Plugins page and review screen | `apps/desktop/plugins_ui.blood` |

Keeping the interpreter in a package with no capabilities means the compiler refuses any code there that tries to touch files, the network or processes.

These need to change so they accept more than the built-in entries:

- `serum.Preset` is a fixed list of eight. Appearance has to accept a set of colors that isn't in that list.
- `starter_catalog`, `project_palette_catalog`, `feature_recipes` and `help_topics` return built-in lists. Each needs a version that adds plugin entries.
- `AdvisoryWarning` holds a line number. Plugin notes also need a range and an optional fix, so they have a list of their own under the app's in the Checks panel.
- `EditorCompletionKind` has a kind for plugin entries.

## 8. Milestones

Each one can be shipped by itself.

1. **Themes and snippets.** Built. `plugin.yml`, installing from a folder or ZIP, the Plugins page, on, off and remove. One built-in theme is also written as a plugin, to prove the format (`examples/plugins/fjord`). A plugin with parts from a later milestone is refused with a message that says which.
2. **Starters, recipes and help.** Built. Starters are on the start screen and in Switch site, recipes on the Build workflow page, and help in a group of its own. The landing starter is also written as a plugin (`examples/plugins/landing-site`), and `examples/plugins/notice-box` has a recipe, a snippet and help.
3. **Scripts.** Built. Commands are in Search, notes in the Checks panel and suggestions in the list beside the caret. The three functions in section 4 are the plugin `examples/plugins/better-writing`, with a command that counts words. The trial's limit of 2,500,000 steps for a check was too low for a pattern that also knows accented letters, so it is now 5,000,000. The other limits held.
4. **For authors.** Built. Help has a topic on writing scripts, and a test runs each of its examples. A plugin installed from a folder has Reload, and errors can be copied.

## 9. Testing

- `plugin.yml`: valid, unknown keys, wrong types, bad paths, duplicate ids, newer format
- ZIP files: paths that leave the folder, links, huge unpacked sizes, names that differ only in case, damaged files
- Installing: cut off halfway, updating, and removing while the plugin's theme is in use
- Scripts: each hostile script from the trial as a permanent test, plus results with bad positions, split characters, overlapping edits and wrong types
- Undo returns a file to the same bytes after a plugin command
- A site made with a plugin's starter builds with stock Bouze after the plugin is removed

## 10. Decisions needed

1. **Is Lua acceptable as the language?** It is the only sandboxed interpreter Blood ships, and it is easy to learn. Recommended: yes.
2. **Should scripts be allowed to see the list of all pages?** It makes link suggestions possible. Recommended: yes, for plugins that ask, shown on the review screen.
3. **May a plugin's check offer a one-click fix?** Recommended: yes, one note at a time, with no "fix all" in the first version.
4. **Should milestone 1 ship before scripts exist?** Recommended: yes. It tests the format and the install steps with the least risk.
