# rstx-kpart

**A reStructuredText preview for KDE's Kate, built on [rstx](https://github.com/eseifert/rstx).**

`rstxpart` is a Qt6/KF6 KParts plugin that renders `.rst` files. Kate's Preview plugin (and any other KParts host, such as Konqueror) can show a live preview of reStructuredText documents with it, the same way KDE's markdownpart does for Markdown. Parsing and rendering happen in rstx, a fast and safe reStructuredText library with a C ABI; this project is the thin KDE integration on top of it.

> **Status: planning.** There is no code yet. rstx itself is still in development; the KPart will start once rstx's HTML writer and C API are usable. See [docs/design.md](docs/design.md).

## Relation to rstx

This repository is deliberately separate from rstx: it keeps the Qt and KDE build dependencies out of the library, follows KDE's conventions (ECM, KF6, REUSE) and can go through KDE's review process on its own. It uses rstx only through the installed C library (`find_package(rstx)` or pkg-config), like any other application.

## License

Copyright 2026 Erich Seifert <dev@erichseifert.de>

Licensed under the GNU Lesser General Public License, version 2.1 or (at your option) any later version; see [LICENSE](LICENSE). `LICENSES/LGPL-2.1-or-later.txt` is a link to it, for [REUSE](https://reuse.software) tooling. rstx itself is MIT OR Apache-2.0.
