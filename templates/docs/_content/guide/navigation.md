---
title: Navigation
description: Edit the header links and the documentation sidebar tree.
layout: doc.html
---
This starter uses two ordinary data files for navigation. Both are YAML lists that you can edit in any text editor.

## Header links

`_data/nav.yml` controls the links in the top bar:

```yaml
- label: Home
  url: /
- label: Guide
  url: /guide/
- label: Reference
  url: /reference/
- label: Search
  url: /search/
```

## Sidebar tree

`_data/sidebar.yml` controls the sidebar. Sections contain groups, and each group contains links:

```yaml
- label: Guide
  items:
    - label: Overview
      items:
        - { label: Guide home, link: /guide/ }
        - { label: Getting started, link: /guide/getting-started/ }
```

The active page is highlighted automatically, and previous/next links follow the sidebar order.

## Previous and next links

The pager at the bottom of each page comes from the sidebar order. Reorder items in `_data/sidebar.yml` to change the reading path, and keep the guide pages in the order you want readers to follow.
