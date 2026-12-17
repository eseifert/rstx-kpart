# rstx-kpart

**A reStructuredText preview for KDE's Kate, built on [rstx](https://github.com/eseifert/rstx).**

`rstxpart` is a Qt6/KF6 KParts plugin that renders `.rst` files. Kate's Preview plugin (and any other KParts host, such as Konqueror) can show a live preview of reStructuredText documents with it, the same way KDE's markdownpart does for Markdown. Parsing and rendering happen in rstx, a fast and safe reStructuredText library with a C ABI; this project is the thin KDE integration on top of it.

> **Status: first release (0.1.0).** The KPart renders files and live previews in Kate and Konqueror and follows links, with a find bar. See [docs/design.md](docs/design.md).

![Kate with a reStructuredText file and its preview in the Breeze Dark colour scheme](docs/rstx-kpart-dark.png)

## Relation to rstx

This repository is deliberately separate from rstx: it keeps the Qt and KDE build dependencies out of the library, follows KDE's conventions (ECM, KF6, REUSE) and can go through KDE's review process on its own. It uses rstx only through the installed C library (found through its pkg-config file), like any other application.

## Building

Requirements: CMake 3.16, Extra CMake Modules, Qt 6.7 and KDE Frameworks 6.3 (KParts, KIO, WidgetsAddons, ColorScheme, I18n, SyntaxHighlighting), and rstx's C library 0.4.2 or later with its `rstx.pc` (from a distribution package, a [release](https://github.com/eseifert/rstx/releases) archive, or built from source with `cargo cinstall -p rstx-capi --profile release-capi --prefix PREFIX --libdir lib`).

```sh
cmake -B build -DCMAKE_INSTALL_PREFIX=/usr
cmake --build build
ctest --test-dir build
cmake --install build
```

If rstx is not installed where pkg-config looks, set `PKG_CONFIG_PATH=PREFIX/lib/pkgconfig` for the first command (and `LD_LIBRARY_PATH=PREFIX/lib` for the tests).

## Usage

In Kate, enable the Preview plugin (Settings → Configure Kate → Plugins), open an `.rst` file and show the Preview sidebar: it renders the document as you type. Konqueror and other KParts hosts offer the part as "reStructuredText View" for `text/x-rst` files. Konqueror opens text files in an external application by default; to show `.rst` files in its window, choose "Show file in embedded viewer" for `text/x-rst` in the Embedding tab of System Settings → File Associations.

The part's View menu (in Kate, the menu button of the Preview sidebar) has two settings, which apply to every preview: *Sphinx Directives and Roles* (on by default) renders the directives and roles of Sphinx that make sense in a single document, such as `code-block`, `versionadded` and `:func:`; turned off, only docutils' are known. *Include Files* (on by default) lets directives such as `include` and `literalinclude` read files from the document's folder and below; nothing outside it is ever read, and `raw` is always disabled. Warnings and errors show in a bar above the page, and where they occur in the page as docutils shows them. The page takes its colours from the desktop's colour scheme, light or dark, and highlights code in the colours of Kate's matching theme (Breeze Light or Breeze Dark).

If the part is installed to a prefix outside the system's, add its plugin directory (`KDE_INSTALL_PLUGINDIR`, such as `PREFIX/lib64/qt6/plugins`) to `QT_PLUGIN_PATH` before starting Kate. Kate's Preview takes the first part offered for the document's type, and this one is offered before Okular's and Kate's own for `text/x-rst`.

## Packaging

Release archives (`rstx-kpart-VERSION.tar.xz`, with a `SHA256SUMS` file) are on the [releases page](https://github.com/eseifert/rstx-kpart/releases); each is made with `git archive` from its tag (`vVERSION`), which is signed with an SSH key. The build needs the requirements above; at run time the part needs rstx's shared library and the KDE Frameworks it links. rstx's soname carries its minor version while it is below 1.0 (`librstx.so.0.4` for 0.4.x), so the part has to be rebuilt when rstx moves to a new minor version. It installs the plugin `rstxpart.so` into `KDE_INSTALL_PLUGINDIR/kf6/parts`, its AppStream metadata `de.erichseifert.rstxpart.metainfo.xml`, and the translations in `po/` when there are any. rstx's options in a distribution package matter only for its C library: the part uses neither rstx's command-line program nor its language server.

## License

Copyright 2026 Erich Seifert <dev@erichseifert.de>

Licensed under the GNU Lesser General Public License, version 2.1 or (at your option) any later version; see [LICENSE](LICENSE). `LICENSES/LGPL-2.1-or-later.txt` is a link to it, for [REUSE](https://reuse.software) tooling. The AppStream metadata is CC0-1.0, as is usual for it. rstx itself is MIT OR Apache-2.0.
