---
title: Archive
description: Every post on the site, grouped by year.
layout: page.html
---
{%- assign years = collections.post | reverse | group_by: "date", format: "%Y" -%}
{%- for year in years %}
## {{ year.label }}

<ul class="archive-list">
  {%- for post in year.items %}
  <li>
    <a href="{{ post.url | replace: 'index.html', '' }}">{{ post.data.title }}</a>
    {%- if post.date %}
    <time datetime="{{ post.date | date_to_xmlschema }}">{{ post.date | date: "%B %-d, %Y" }}</time>
    {%- endif %}
  </li>
  {%- endfor %}
</ul>
{%- endfor %}
