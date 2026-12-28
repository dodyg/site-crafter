---
title: Configuration
description: The bouze.yml file and data files used by this documentation starter.
layout: doc.html
---
The starter uses a small, explicit `bouze.yml` workflow so search, headings, the sidebar, and link checking all run on every build.

## Site settings

```yaml
site:
  url: https://example.com

markdown:
  extensions: [pipetables, footnotes, tasklists, autolinks, alerts, customcontainers]
```

Update `site.url` to the address where the site will be published. It is used for canonical links, the sitemap, and absolute URLs.

## Data files

| File | Purpose |
| --- | --- |
| `_data/site.yml` | Site title, description, tagline, language, author, logo, and favicon. |
| `_data/nav.yml` | Links in the top navigation bar. |
| `_data/sidebar.yml` | Sections and links in the documentation sidebar. |
| `_includes/home.html` | Layout that renders the `sections` front matter on the documentation home page. |

## Build steps

The workflow runs these steps in order:

1. `site-data` and `folder-data` load YAML data.
2. `pages`, `permalink`, and `collections` parse front matter and assign clean URLs.
3. `render`, `markdown`, `headings`, and `layout` produce the HTML pages.
4. `links`, `search`, `sitemap`, and `check-links` validate links, build the search index, generate the sitemap, and check for broken internal links.

> [!IMPORTANT]
> If you remove the `links` step, remove or wire down `search` and `check-links` as well so the workflow has no unknown dependencies.
