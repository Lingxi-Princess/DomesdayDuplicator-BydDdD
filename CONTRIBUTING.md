# Contributing to BydDdD

Thanks for wanting to help. BydDdD is a modified build of the Domesday
Duplicator capture application; its engine and conventions come from
upstream, and this project keeps them.

## Before you start

- **This is an unofficial build.** Do not present changes here as upstream
  changes, and do not imply the upstream author has endorsed anything in this
  repository.
- **No attribution to tools or vendors.** Commit messages, pull requests,
  code comments and documentation describe *the change*, never the tools used
  to make it. No "generated with", no co-author trailers naming a tool or
  service, no vendor links in release notes. This is the upstream project's
  Rule 2 and it applies here.
- **Do not run git operations on someone else's behalf.** Commits, tags,
  pushes and branch deletions are the maintainer's call, asked for
  explicitly each time.

## Building

Windows + MSYS2 UCRT64. The complete package list and the packaging inputs
are in [docs/BUILD.md](docs/BUILD.md). In short:

```bash
cmake -B build -S . -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build
ctest --test-dir build --label-exclude hil
```

`-DDDD_COMMIT=<hash>` stamps the build (About and `--version` show it). The
release artifacts use `bb2e11aa`, the upstream commit this fork is built
from.

## Where code goes

- `src/capture/` — the engine. **Qt-free, by rule.** Anything that can be
  tested without a display, a USB device or a QApplication belongs here:
  formats, writers, protocol arithmetic, command construction, the
  downgrade runner.
- `src/analysis/`, `src/player/` — Qt-free sub-engines.
- `src/gui/` — the Qt layer: window, panels, dialogs, worker threads,
  translations.
- `tests/` — unit (engine), golden, functional, GUI unit and widget tests.
  A logic change without a test that would fail if it were undone is not
  finished.

New user-facing strings must be added to
`src/gui/translations/bydddd_zh_CN.ts` with a Chinese translation, and any
panel or dialog that owns them should re-translate in `changeEvent`
(`QEvent::LanguageChange`). Note that Qt 6.9 uses the fully qualified class
name as the translation context (`ddd::gui::MyDialog`), so the `.ts` entries
must use that spelling.

## Verification

State how a change was verified in the pull request: the component, the
toolchain, what you ran and what you observed. "Builds on my machine" is not
verification of a capture path; the hardware-in-the-loop procedure in the
upstream `TESTING.md` is the reference for anything that touches it.

For the firmware downgrade tool, `--dry-run` is the side-effect-free check
and the 3.1.0 bundle install is reversible; the 3.0 FX3 flash is one-way
without the J4 jumper, so say explicitly what you tested on hardware.

## Pull requests

- One concern per pull request. A re-layout and a behaviour change cannot be
  reviewed or reverted independently.
- Do not reformat code you are not otherwise changing.
- Keep vendored code (`src/vendor/`) byte-identical.
- Update `CHANGELOG.md` under the unreleased heading for user-visible changes.
- Use the pull request template.

## Licence

Contributions are accepted under GPL-3.0-or-later, the licence of the project
and of the upstream application. New files carry the SPDX header:

```c
/************************************************************************

    my_file.cpp

    What this file is
    BydDdD - LaserDisc RF sampler
    SPDX-FileCopyrightText: <year> <your name>
    SPDX-License-Identifier: GPL-3.0-or-later

************************************************************************/
```
