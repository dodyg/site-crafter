A notice is a box with a title and a line of text, such as opening hours or a closure.

## Once for each site

1. Open **Build workflow** and choose **Notice box** under **From plugins**.
2. Press **Review change** and look at what it adds.
3. Press **Apply change**.

This puts `notice.html` in your site's includes folder. You can change how the box looks there.

## On a page

Open the page in **Source**, choose **Insert** and then **Notice box**. Type the title and the text between the quotation marks:

```liquid
{% render "notice.html", title: "Closed on Monday", text: "We are back on Tuesday at nine." %}
```

The file belongs to your site, so pages with a notice keep working after you remove the plugin.
