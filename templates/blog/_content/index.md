---
title: Home
description: A personal blog about design, writing, and building thoughtful things on the web.
layout: home.html
sections:
  - type: hero
    eyebrow: Journal
    title: Field Notes
    lede: A personal blog about design, writing, and building thoughtful things on the web.
---
<section class="container post-list-section" aria-labelledby="latest-title">
  <div class="section-head">
    <h2 id="latest-title">Latest writing</h2>
    <a class="text-link" href="/archive/">Full archive</a>
  </div>
  <ul class="post-list">
    {%- for post in collections.post reversed %}
    <li class="post-card">
      <article>
        <h3><a href="{{ post.url | replace: 'index.html', '' }}">{{ post.data.title }}</a></h3>
        <p class="post-meta">
          {%- if post.date %}
          <time datetime="{{ post.date | date_to_xmlschema }}">{{ post.date | date: "%B %-d, %Y" }}</time>
          <span aria-hidden="true">·</span>
          {%- endif %}
          <span>{{ post | reading_time }} min read</span>
        </p>
        <div class="post-excerpt">{{ post | excerpt }}</div>
        {%- if post.data.tags.size > 0 %}
        <ul class="tag-list" aria-label="Tags for {{ post.data.title }}">
          {%- for raw_tag in post.data.tags %}
          {%- assign tag = raw_tag | term: "tags" %}
          <li><a class="tag" href="/tags/{{ tag.slug }}/">#{{ tag.label }}</a></li>
          {%- endfor %}
        </ul>
        {%- endif %}
      </article>
    </li>
    {%- endfor %}
  </ul>
</section>
