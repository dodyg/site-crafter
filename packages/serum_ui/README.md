# SerumUI for Site Crafter

Adapted from [SerumUI at c278720](https://github.com/rishabhx29/serumui/tree/c2787205655a828ca6da7d80706e3f366a030053/src/components) by Rishabh Tripathi. Keep the [MIT license](LICENSE) with these sources.

This local package targets Blood 0.0.26. Colors, fonts and sizes come from the `serum.Appearance` service (`look.blood`): provide it once around the app's drawing, then use `serum.palette`, `serum.font`, `serum.page_font`, `serum.code_font` and `serum.scaled`. The eight presets in `presets.blood` each have a light and a dark side; `look_tests.blood` checks their contrast. The desktop owns the application state, modal windows, shortcuts, and file operations.

| Component | Upstream source | Local behavior |
| --- | --- | --- |
| Code diff | `code_diff.blood` | Accepts typed rows, paths and line numbers. Wraps long lines in a scrollable review. |
| File tree | `file_tree.blood` | Uses real directory flags, stable paths, folded folders and source indices. |
| Command palette | `command.blood` | Renders one page from the filtered search results and uses native shortcut labels. |
| Status dot | `badge.blood` | Accepts a semantic color alongside a textual status. |
| Data table | `datatable.blood` | Fits columns to the panel, supports details and omits actions on read-only rows. |
| Stepper | `stepper.blood` | Highlights the current stage of site creation or export. |
| Collapsible sidebar | `collapsible_sidebar.blood` | Hosts the real file browser and takes no space when folded. The host keeps the toggle in view. |
| Icon button, tooltip, segments, corner menu | `toolbar.blood` | Local. An icon button always has a name for screen readers and shows it under the pointer. |

The icons in `icons.blood` are paths from [Lucide](https://lucide.dev), used under the [ISC license](https://lucide.dev/license).

Run `blood test` from the workspace root for component and host interaction tests.
