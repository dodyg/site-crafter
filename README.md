<img src="apps/desktop/icon/icon.svg" width="96" alt="">

# Site Crafter

Site Crafter is a Windows desktop app for building websites. You write pages, drop in images, see the result in your browser, and export the finished site as a folder or a ZIP.

[Bouze](https://github.com/sebastienros/bouze) builds the sites. Everything you make is ordinary Markdown, HTML and YAML, so you can open the same files in any other editor.

It's early days. The app runs on Windows on ARM, there's no installer yet, and for now you have to build it yourself.

## Using it

Open a site you already have, or start from one of the [starters](templates/README.md): a landing page, a blog or a documentation site. Your files are on the left and the editor is on the right.

You can edit a Markdown page as formatted blocks (Visual), as plain text (Source), or with the text and the page side by side (Split). Other files open as text, with syntax colors and an outline. In YAML files the editor also points out likely mistakes, such as a missing colon or a name you've used twice.

The sidebar also has your media library, the build steps, the site settings and the app's own themes and fonts. The buttons above the page show its details, what it links to, any problems, and earlier saves you can go back to.

You can drop images and other files from File Explorer onto the window. They are copied into the site and added to the open page. When you rename or move a page, the app can update the links to it and redirect its old address.

If the site is in a Git repository, **Changes** shows what you changed since the last commit and lets you commit the files you choose. It never commits or pushes by itself.

**Open preview** shows the site in your browser. When you're happy with it, **Publish** builds the final version for you to export. Putting it on a web host is up to you.

If you quit with unsaved work, the app asks first. If it crashes, it offers to bring your text back.

Press **F1** for help with whatever is on screen. The Help page also explains every setting in `bouze.yml`, each build step, and how to add things like a blog, a feed or site search.

The **Plugins** page installs things that other people made: themes, snippets, site starters, recipes, help, and scripts that check or change your text. There are five small ones to try, or to copy, in [examples/plugins](examples/plugins).

### Shortcuts

| Keys | What they do |
| --- | --- |
| F1 | Help |
| Ctrl+P | Find a file, command or help topic |
| Ctrl+S | Save |
| Ctrl+Z / Ctrl+Y | Undo / redo |
| Ctrl+Space | Suggest names and values |
| Ctrl+/ | Comment lines out, or back in |
| Ctrl+D | Duplicate a line |
| Ctrl+Delete, Ctrl+Backspace | Delete the next or previous word |
| Alt+Up / Alt+Down | Move a line |
| Tab / Shift+Tab | Indent / unindent |
| Ctrl+L | Tick a task checkbox |
| Ctrl+Q | Quit |

## Building it

You'll need:

- [Blood 0.0.29](https://github.com/anomalyco/blood/releases/tag/v0.0.29)
- Clang 16 or newer
- the Windows 10 or 11 SDK
- Bouze, either on your `PATH` or as `bouze.exe` next to the app

Blood needs a small workaround for Clang on ARM ([blood#214](https://github.com/anomalyco/blood/issues/214)). Run this from the project folder in PowerShell:

```powershell
New-Item -ItemType Directory -Force .build | Out-Null
$clang = (Get-Command clang.exe -ErrorAction SilentlyContinue).Source
if (-not $clang) { $clang = Join-Path $env:ProgramFiles 'LLVM\bin\clang.exe' }
& $clang -O2 tools/blood-clang/clang-noasm.c -o .build/clang-noasm.exe
$env:BLOOD_CC = (Resolve-Path .build/clang-noasm.exe).Path
```

The last line only lasts until you close the window, so set `BLOOD_CC` again next time. If Clang lives somewhere unusual, point `BLOOD_REAL_CC` at it.

Then fetch the packages, build the app and start it:

```powershell
blood pkg fetch
blood build sitecrafter.desktop.main --target windows-arm64 -o .build/desktop.exe
.\.build\desktop.exe
```

### The server for AI agents

A second program lets an AI agent build and change a site through the [Model Context Protocol](https://modelcontextprotocol.io) (MCP). It has no window. Build it like this:

```powershell
blood build sitecrafter.mcp.main --target windows-arm64 -o .build/sitecrafter-mcp.exe
```

Then add it to your MCP client, one entry for each site. Most clients read a JSON file like this one:

```json
{
  "mcpServers": {
    "my-site": {
      "command": "C:\\path\\to\\sitecrafter-mcp.exe",
      "args": ["--root", "C:\\path\\to\\my-site", "--templates", "C:\\path\\to\\site-crafter\\templates"]
    }
  }
}
```

With Claude Code you can add it from the command line:

```powershell
claude mcp add my-site -- C:\path\to\sitecrafter-mcp.exe --root C:\path\to\my-site --templates C:\path\to\site-crafter\templates
```

| Option | What it does |
| --- | --- |
| `--root` | The site's folder. The agent can't read or change anything outside it. The folder may be empty or not exist yet. |
| `--templates` | The folder with the starters. Needed only to start a new site. |
| `--bouze` | The Bouze program. Without it, the one next to the server is used, or the one on your `PATH`. |
| `--media-from` | A folder that images and other files may be copied from. You can give it more than once. |
| `--allow-programs` | Allow build steps that start other programs, or that reach outside the site. Leave it out unless you trust everything the agent reads. |

The agent can start a site from a starter, read and change its files, move pages and update the links to them, add images and features, look for mistakes, and build the site. It can't publish, commit or push. It has to read a file before it changes it, and a change is refused if the file was saved by someone else in the meantime, so you can keep the same site open in the app.

### If fetching fails

`unable to access 'NUL': Invalid argument` means your version of Git doesn't get along with Blood. We've seen it with Git for Windows 2.50.1. You don't have to replace your Git: download `MinGit-2.56.1.2-arm64.zip` from [this release](https://github.com/git-for-windows/git/releases/tag/v2.56.1.windows.2), unzip it to `%LOCALAPPDATA%\Programs\MinGit`, and tell Blood to use that copy:

```powershell
$env:BLOOD_GIT = Join-Path $env:LOCALAPPDATA 'Programs\MinGit\cmd\git.exe'
blood pkg fetch
```

## Working on the code

Run `blood test` as you go, and `blood check` and `blood lint` before you commit.

The app itself is in `apps/desktop`, and the server for AI agents in `apps/mcp`. Behind them, `packages/editor` handles text and languages, `packages/editor.ui` draws the editor, and `packages/app` looks after projects, builds, previews and exports. `packages/file_drop` is the small piece of C that lets Windows drop files on the window. The buttons, dialogs and other controls are in `packages/serum_ui` and `packages/blood_ui`.

[The requirements](docs/requirements.md) say what we're aiming for, and [the editor plan](docs/editor-control-plan.md) keeps track of how far along it is.

## License

[MIT](LICENSE)
