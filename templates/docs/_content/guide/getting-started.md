---
title: Getting started
description: Build the documentation site locally and preview it in a browser.
layout: doc.html
---
This page covers the first run: check the files, build the site, and preview the output.

## Before you begin

A Bouze site needs no configuration file to start, but this starter includes a `bouze.yml` so the build steps are explicit. The important folders are:

- `_content/` — Markdown pages and static assets such as the stylesheet.
- `_data/` — site metadata, header navigation, and the sidebar tree.
- `_includes/` — Liquid layouts and reusable partials.

## Build and preview

Build the site into an output folder:

```sh
bouze -s . -o _site
```

Or start the local preview server, which rebuilds when files change:

```sh
bouze serve -s . --port 8080
```

The preview server shows drafts by default. Use `--no-drafts` to see the production view.

## Next steps

Continue with [Writing pages](writing-pages.md) to add content, or read [Navigation](navigation.md) to update the links around it.
