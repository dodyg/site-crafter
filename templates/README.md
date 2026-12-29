# Site Crafter starter templates

Three standalone Bouze starter projects that build with the stock `bouze` CLI and stay editable in any text editor. Each template also ships an optional, app-side manifest under `.bouze/site-crafter/template-manifest.json`; it is ordinary project metadata, not a build input or a proprietary site format.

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

Each template is a complete Bouze project: copy its folder elsewhere and run `bouze -s .` to build into `_site/` (each template's `.gitignore` excludes `_site/` and `.bouze/`). Build output is generated and must not be committed.

## What each template contains

- **`bouze.yml`** — site settings and, where needed, an explicit stock Bouze workflow. `site.url` is a placeholder (`https://example.com`); change it before deploying.
- **`_data/site.yml`** — site title, description, tagline, language, author, logo, favicon, and contact details used by layouts and metadata.
- **`_data/nav.yml`** — header navigation entries (`label` and `url`).
- **`_data/sidebar.yml`** (docs) — documentation sidebar sections, groups, and links.
- **`_content/`** — Markdown pages with YAML front matter, folder data, and static assets. Every template includes `404.md` with `permalink: /404.html` and a custom `assets/styles.css`.
- **`_includes/`** — Liquid layouts (`base.html`, `home.html`, plus `page.html`, `post.html` or `doc.html`) and shared partials (`nav.html`, `footer.html`, `sidebar.html`).
- **`.bouze/site-crafter/template-manifest.json`** — optional versioned Site Crafter manifest describing editable settings, navigation source, and structured section schemas for the template.

## Optional Site Crafter manifest

The manifest is format version `1`. It describes:

- **Template identity** — `sitecrafter.landing`, `sitecrafter.blog`, or `sitecrafter.docs`, with the matching template kind.
- **Editable settings** — site identity keys in `_data/site.yml` and CSS custom properties in `_content/assets/styles.css`, such as `--accent`, `--bg`, `--ink`, and the font stacks.
- **Navigation source** — `_data/nav.yml` with `label` and `url` keys.
- **Structured sections** — reusable schemas (`hero`, `features`, `gallery`, `testimonial`, `cta`, `contact`, `rich_text`) and a binding for the template's home page (`_content/index.html` for landing, `_content/index.md` for blog and docs) rendered by `_includes/home.html`.

Structured section values live only in ordinary YAML front matter under `sections:` on the bound page; `_includes/home.html` renders them with Liquid and each template's CSS. Settings edit ordinary top-level scalars in `_data/site.yml` or CSS custom properties in `_content/assets/styles.css`. No proprietary files or keys are placed inside `_content/`, `_data/`, or `_includes/`, and `bouze.yml` contains only stock Bouze keys.

The manifest is optional. Bouze ignores `.bouze/`, removing `.bouze/site-crafter/` leaves the project fully editable as ordinary source, and every template builds with or without the manifest.

## Editing without Site Crafter

- Change the site name, description, logo, favicon, and contact details in `_data/site.yml`.
- Edit home page sections in the `sections` YAML front matter of `_content/index.html` (landing) or `_content/index.md` (blog and docs). The allowed section types and fields are described in the manifest; the rendering markup is plain Liquid in `_includes/home.html`.
- Add a Markdown page under `_content/` with `title`, `description`, and the appropriate `layout` in its front matter.
- Update header links in `_data/nav.yml`; update documentation sidebar links in `_data/sidebar.yml`.
- Adjust colors, spacing, and typography in `_content/assets/styles.css`. All templates use system fonts and support light and dark color schemes.
- Change the 404 message in `_content/404.md`; it is written to `/404.html` for static hosts.
- Blog posts live in `_content/posts/`; set `draft: true` or a future `date` on a post to keep it out of a production build. Tags create archive pages automatically.

## Accessibility and output

The templates produce semantic landmarks, a skip link, keyboard focus styles, visible current-page states, responsive layouts, sufficient color contrast, and reduced-motion support. All generated HTML, CSS, and the documentation search runtime come from stock Bouze steps. The documentation template wires `check-links` so broken internal links fail the build.
