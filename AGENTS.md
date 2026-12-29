This is a Blood workspace (`workspace.blood` + `package.blood` packages).

Run `blood guide` for syntax, `blood guide std` for typed standard-library signatures, and `blood guide list` for all topics. Run `blood test` while editing; use `blood check`, `blood lint`, and `blood build` as the finish gate.

On Windows ARM64, set `BLOOD_CC` to the `tools/blood-clang/clang-noasm.c` wrapper as described in `README.md` before `blood test` or `blood build`: Blood 0.0.26 passes `-fno-gnu-inline-asm` to fetched package C sources, which Clang's Windows ARM64 `intrin.h` rejects (anomalyco/blood#214).

Project documents:

- `docs/requirements.md` — product requirements
- `docs/editor-control-plan.md` — editor and language-support plan

The first delivery target is Windows ARM64. Do not add FullBleed code or macOS/AppKit dependencies.
