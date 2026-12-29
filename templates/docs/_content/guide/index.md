---
title: Guide
description: How to set up, write, and organize this documentation site.
layout: doc.html
---
This guide walks through the files that make up a Bouze documentation site and shows how to add pages without touching the layouts.

## What you will find here

- [Getting started](getting-started.md) — build the site locally and preview it in a browser.
- [Writing pages](writing-pages.md) — front matter, Markdown, headings, and links.
- [Navigation](navigation.md) — edit the header links and the sidebar tree.

## The short version

1. Change the site title, description, and tagline in `_data/site.yml`.
2. Add Markdown files under `_content/guide/` or `_content/reference/`.
3. Add sidebar links in `_data/sidebar.yml` and top links in `_data/nav.yml`.
4. Build with `bouze -s .` or preview with `bouze serve -s .`.

> [!TIP]
> Every page in this starter is ordinary Markdown with YAML front matter, so it stays editable in any text editor.
