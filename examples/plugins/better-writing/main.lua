-- Every function gets a table about the open file and returns what should happen.
-- The names match the ids in plugin.yml, with underscores for hyphens.

-- Letters outside English are two or more bytes, all of them above 127. That is why the patterns
-- below have \128-\255 next to %a (letters) and %w (letters and digits).

-- Small words stay small inside a title.
local small = {
  a = true, an = true, ["and"] = true, at = true, by = true, ["for"] = true, ["in"] = true,
  of = true, on = true, ["or"] = true, the = true, to = true, with = true,
}

return {
  commands = {
    title_case = function(page)
      if page.selection == "" then
        return { message = "Select some text first." }
      end
      local first = true
      local text = string.gsub(page.selection, "([%a\128-\255])([%w\128-\255']*)", function(a, b)
        local word = string.lower(a .. b)
        if small[word] and not first then return word end
        first = false
        return string.upper(a) .. b
      end)
      return { replace = text }
    end,

    count_words = function(page)
      local text, what = page.selection, "the selection"
      if text == "" then
        -- Leave out the page details at the top.
        text, what = string.gsub(page.text, "^%-%-%-\r?\n.-\n%-%-%-", "", 1), "this page"
      end
      local _, count = string.gsub(text, "[%w\128-\255][%w\128-\255'%-]*", "")
      return { message = count .. " words in " .. what .. "." }
    end,
  },

  checks = {
    repeated_words = function(page)
      local found, at = {}, 1
      while true do
        local first, last, a, gap, b = string.find(page.text,
          "%f[%w\128-\255]([%a\128-\255]+)(%s+)([%a\128-\255]+)%f[^%w\128-\255]", at)
        if not first then return found end
        -- An empty line starts a new paragraph, where the same word may well come again.
        local _, lines = string.gsub(gap, "\n", "")
        if string.lower(a) == string.lower(b) and lines < 2 then
          found[#found + 1] = {
            first = first, last = last,
            message = "'" .. a .. "' is written twice.",
            fix = a,
          }
          at = last + 1
        else
          at = first + #a
        end
      end
    end,
  },

  suggestions = {
    pages = function(page)
      local out = {}
      for _, other in ipairs(page.site) do
        local title = string.lower(other.title)
        if string.find(title, page.query, 1, true) or string.find(other.url, page.query, 1, true) then
          out[#out + 1] = { label = other.title, insert = other.url, detail = other.url }
        end
      end
      return out
    end,
  },
}
