---
title: Writing pages
description: Add Markdown pages with front matter, headings, and links.
layout: doc.html
---
Every page is a Markdown file inside `_content/`. The folder path becomes the page URL, so `_content/guide/writing-pages.md` is published at `/guide/writing-pages/`.

## Front matter

Start each page with a YAML block. `title` and `description` are used by the layout and by search:

```yaml
---
title: Writing pages
description: Add Markdown pages with front matter, headings, and links.
layout: doc.html
---
```

## Home page sections

The documentation home page uses `layout: home.html` and ordinary YAML front matter under `sections:` (for example a `hero` and a `features` block). Edit those values in source to change the landing content; the section markup lives in `_includes/home.html`.

## Headings and table of contents

The layout automatically builds the “On this page” list from your `##` and `###` headings. Keep one `#` heading for the page title — the layout prints it from front matter — and use `##` for sections.

## Markdown features

The starter enables pipe tables, footnotes, task lists, autolinks, alerts, and custom asides. For example:

| Task | Where to edit |
| --- | --- |
| Change the site name | `_data/site.yml` |
| Add a page | `_content/` |
| Add a sidebar link | `_data/sidebar.yml` |

- [x] Front matter and Markdown
- [x] Search indexing
- [ ] Your next page

> [!NOTE]
> Links to other Markdown files such as [Navigation](navigation.md) are rewritten to clean URLs during the build.

## Configuration reference

See [Configuration](/reference/configuration/) for the `bouze.yml` keys used by this starter.
