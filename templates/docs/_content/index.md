---
title: Atlas Docs
description: Documentation starter for a product, project, or team handbook.
layout: base.html
search: false
---
<main id="main" class="docs-home">
  <section class="hero">
    <div class="container hero__inner">
      <p class="eyebrow">Documentation</p>
      <h1>{{ site.title }}</h1>
      <p class="lede">{{ site.description }}</p>
      <div class="actions">
        <a class="button" href="/guide/getting-started/">Start reading</a>
        <a class="button button--ghost" href="/reference/">Browse reference</a>
      </div>
    </div>
  </section>
  <section class="container home-links" aria-labelledby="explore-title">
    <h2 id="explore-title">Explore the docs</h2>
    <ul class="card-grid">
      <li class="card">
        <h3><a href="/guide/">Guide</a></h3>
        <p>Step-by-step pages for setting up, writing, and organizing your documentation.</p>
      </li>
      <li class="card">
        <h3><a href="/reference/">Reference</a></h3>
        <p>Look up configuration keys, sidebar structure, and layout conventions.</p>
      </li>
      <li class="card">
        <h3><a href="/search/">Search</a></h3>
        <p>Find a page by keyword with the built-in client-side search.</p>
      </li>
    </ul>
  </section>
</main>
