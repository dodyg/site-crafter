# Vendored BloodUI widgets

Selected MIT-licensed widgets from [withden/blood-ui](https://github.com/withden/blood-ui), vendored as a local Blood package for Site Crafter. Source revision: `8e6415f5ee491d1eb2cfb272db10372e0cf69ab9` (2026-12-28).

## Included

- Foundations: `styles` (`theme`, `spacing`, `radius`, `typography`, `box`), `icon`, `button`, `divider`, `label`.
- Forms: `input`, `textarea`, `checkbox`, `select`, `combobox` (with their headless primitives).
- Surfaces/feedback: `dialog`, `alert_dialog`, `alert`, `toast`, `empty`, `progress`, `spinner`, `tabs`.

The copies keep upstream namespaces (`blood_ui.*`) and source paths under `src/`. The demo app, documentation pages, web/Wasm host, ABI bridge, and unused widgets were not copied.

## Compatibility

Upstream targets Blood 0.0.23. Site Crafter builds with Blood 0.0.25. This selected closure compiles and passes its headless package tests on 0.0.25 without API changes; the only known upstream 0.0.25 adaptation needed by other BloodUI widgets is moving `ui.motion.Token`/`ui.motion.Spring` to `motion.Token`/`motion.Spring` (drawer, sheet, switch, accordion), none of which are vendored here.

Local adaptations: `CheckboxPalette` and `TextareaPalette` are marked `@derive(Copy)` to satisfy the workspace lint gate; the root `blood-lint.json` allows `bool_param_flag` and `swappable_str_params` because the vendored public component signatures intentionally preserve upstream positional arguments. `src/vendor_tests.blood` adds headless render and interaction coverage for the vendored subset.

## Licensing

Upstream BloodUI is MIT licensed; see `LICENSE`. Icon geometry follows Lucide (ISC) and Feather-derived icons (MIT); see `NOTICE`. Preserve both files when updating or redistributing these sources.

## Integration notes

- Components use `blood_ui.styles.theme.Theme`; adapt Site Crafter's current `ui.Theme` colors before using them in the shell.
- `dialog`, `alert_dialog`, `select`, and `combobox` require a full-viewport root overlay `stack` and their overlay state. Several generic entry points require `Msg: std.Clone`.
- The package is deliberately not wired into `apps/desktop` yet.
