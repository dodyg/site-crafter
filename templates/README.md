# Site Crafter starter templates

Three standalone Bouze starter projects that build with the stock `bouze` CLI and stay editable in any text editor. They do not contain Site Crafter files, app-only metadata, or proprietary formats.

| Template | Folder | Use it for |
| --- | --- | --- |
| Landing page | `templates/landing/` | A small business or studio site with services, an about page, and contact details. |
| Blog / personal site | `templates/blog/` | A Markdown blog with posts, an archive, tags, and an RSS feed. |
| Documentation | `templates/docs/` | A documentation site with a sidebar, breadcrumbs, previous/next links, a table of contents, and client-side search. |

## Build and preview

Run the stock Bouze executable against any template folder. From the repository root, write to the ignored `.build/` folder so generated files are never committed:

```sh
bouze -s templates/landing -o .build/templates/landing
bouze -s templates/blog -o .build/templates/blog
bouze -s templates/docs -o .build/templates/docs
```

Preview one locally instead:

```sh
bouze serve -s templates/docs --port 8080
```

Each template is a complete Bouze project: copy its folder elsewhere and run `bouze -s .` to build into `_site/` (each template's `.gitignore` excludes `_site/`). Build output is generated and must not be committed.

## What each template contains

- **`bouze.yml`** — site settings and, where needed, an explicit stock Bouze workflow. `site.url` is a placeholder (`https://example.com`); change it before deploying.
- **`_data/site.yml`** — site title, description, tagline, language, author, and contact details used by layouts and metadata.
- **`_data/nav.yml`** — header navigation entries (`label` and `url`).
- **`_data/sidebar.yml`** (docs) — documentation sidebar sections, groups, and links.
- **`_content/`** — Markdown pages with YAML front matter, folder data, and static assets. Every template includes `404.md` with `permalink: /404.html` and a custom `assets/styles.css`.
- **`_includes/`** — Liquid layouts (`base.html`, plus `page.html`, `post.html` or `doc.html`) and shared partials (`nav.html`, `footer.html`, `sidebar.html`).

## Editing without Site Crafter

- Change the site name and description in `_data/site.yml`.
- Add a Markdown page under `_content/` with `title`, `description`, and the appropriate `layout` in its front matter.
- Update header links in `_data/nav.yml`; update documentation sidebar links in `_data/sidebar.yml`.
- Adjust colors, spacing, and typography in `_content/assets/styles.css`. All templates use system fonts and support light and dark color schemes.
- Change the 404 message in `_content/404.md`; it is written to `/404.html` for static hosts.
- Blog posts live in `_content/posts/`; set `draft: true` or a future `date` on a post to keep it out of a production build. Tags create archive pages automatically.

## Accessibility and output

The templates produce semantic landmarks, a skip link, keyboard focus styles, visible current-page states, responsive layouts, sufficient color contrast, and reduced-motion support. All generated HTML, CSS, and the documentation search runtime come from stock Bouze steps. The documentation template wires `check-links` so broken internal links fail the build.
