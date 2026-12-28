---
title: "Tagged: {{ pagination.group.label }}"
description: "Posts tagged {{ pagination.group.label }}."
layout: page.html
pagination:
  data: collections.post
  by: tags
  reverse: true
permalink: "/tags/{{ pagination.group.slug }}/"
---
<ul class="post-list">
  {%- for post in pagination.items %}
  <li class="post-card">
    <article>
      <h2><a href="{{ post.url | replace: 'index.html', '' }}">{{ post.data.title }}</a></h2>
      <p class="post-meta">
        {%- if post.date %}
        <time datetime="{{ post.date | date_to_xmlschema }}">{{ post.date | date: "%B %-d, %Y" }}</time>
        <span aria-hidden="true">·</span>
        {%- endif %}
        <span>{{ post | reading_time }} min read</span>
      </p>
      <div class="post-excerpt">{{ post | excerpt }}</div>
    </article>
  </li>
  {%- endfor %}
</ul>
