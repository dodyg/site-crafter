# Vendored BloodUI widgets

Selected MIT-licensed widgets from [withden/blood-ui](https://github.com/withden/blood-ui), vendored as a local Blood package for Site Crafter. Source revision: `8e6415f5ee491d1eb2cfb272db10372e0cf69ab9` (2026-12-28).

## Included

- Fonts: components take their fonts from `serum.font`, so they follow the font and size chosen in the app.
- Foundations: `styles` (`theme`, `spacing`, `radius`, `typography`, `box`), `icon`, `button`, `divider`, `label`.
- Forms: `input`, `textarea`, `checkbox`, `select`, `combobox` (with their headless primitives).
- Surfaces/feedback: `dialog`, `alert_dialog`, `alert`, `toast`, `empty`, `progress`, `spinner`, `tabs`.

The copies keep upstream namespaces (`blood_ui.*`) and source paths under `src/`. The demo app, documentation pages, web/Wasm host, ABI bridge, and unused widgets were not copied.

## Compatibility

Upstream targets Blood 0.0.23. Site Crafter builds and tests the vendored widgets with Blood 0.0.28. When adding upstream widgets such as drawer, sheet, switch or accordion, use `motion.Token` and `motion.Spring` in place of `ui.motion.Token` and `ui.motion.Spring`.

Local adaptations: `CheckboxPalette` and `TextareaPalette` are marked `@derive(Copy)` to satisfy the workspace lint gate; the root `blood-lint.json` allows `bool_param_flag` and `swappable_str_params` because the vendored public component signatures intentionally preserve upstream positional arguments. `toast_viewport` takes an optional action button. `src/vendor_tests.blood` adds headless render and interaction coverage for the vendored subset.

## Licensing

Upstream BloodUI is MIT licensed; see `LICENSE`. Icon geometry follows Lucide (ISC) and Feather-derived icons (MIT); see `NOTICE`. Preserve both files when updating or redistributing these sources.

## Integration notes

- [The desktop app](../../apps/desktop/package.blood) depends on this local `blood_ui` package. The [export view](../../apps/desktop/export_ui.blood) uses BloodUI buttons to choose how to handle existing files. The [save history view](../../apps/desktop/history_ui.blood) displays a BloodUI dialog with a button for each saved version.
- [`shell_ui_theme()`](../../apps/desktop/shell_ui.blood) maps the chosen `serum.palette()` to the semantic colors in `blood_ui.styles.theme.Theme`. Both views call `shell_ui_theme(true)` for the dark theme.
- `dialog`, `alert_dialog`, `select`, and `combobox` require a full-viewport root overlay `stack` and their overlay state. Several generic entry points require `Msg: std.Clone`. On Blood 0.0.26, `combobox_overlay` also requires `std.Storable` because the search field can store a message in the view before the results callback runs.
