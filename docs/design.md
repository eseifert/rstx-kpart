# rstx-kpart design

The scope and design of `rstxpart`, the reStructuredText preview KPart. The library side (parser, writers, C ABI, security model) is described in [rstx's design document](https://github.com/eseifert/rstx/blob/main/docs/design.md).

## Goal

Kate's Preview plugin shows live previews of documents through KParts. For Markdown it uses KDE's markdownpart; there is nothing comparable for reStructuredText. `rstxpart` fills that gap, using rstx to parse and render, so the preview is fast, safe on untrusted files, and docutils-compatible.

## Design

- A Qt6/KF6 KParts `ReadOnlyPart` for the MIME type `text/x-rst`, modelled on markdownpart.
- Rendering goes through a `QTextBrowser`, using rstx's HTML writer with its Qt rich-text profile. This is lightweight and needs no WebEngine. A WebEngine mode for full CSS and math may follow later.
- rstx is found with `find_package(rstx)` (`cmake/Findrstx.cmake`, over the `rstx.pc` file rstx installs) and used only through its C ABI (`rstx.h`, through the header-only C++ API `rstx.hpp`), so the KPart needs no Rust toolchain and works with distribution packages of librstx. All calls into rstx are in `src/rstxrenderer.cpp`, which turns the text into an HTML page and a list of diagnostics.
- Safe defaults for previewing arbitrary files: `raw` stays disabled, and file insertion (`include` and similar) goes through a resolver sandboxed to the document's directory. The page shows images only from regular files below that directory too (symbolic links resolved), never from elsewhere or from the network; Qt's own image loading, which would read any file the page names, is shut off. rstx never accesses the network.
- Two settings, toggles in the part's View menu kept in `rstxpartrc`: the Sphinx subset and file insertion, both on by default.
- The single-document Sphinx subset is enabled by default, since most real-world `.rst` files are Sphinx-flavoured; cross-document references render as unresolved links. The KPart shows the first warnings and errors in a message bar above the page, and the page shows them where they occur, as docutils does. Sphinx removes system messages from its pages, and so does rstx's Sphinx subset by default; the KPart asks it to keep them with the option `keep_warnings` (Sphinx's setting of that name), which rstx has after 0.4.1. Built against 0.4.1, or run with a library that refuses the option, the Sphinx dialect's page shows no messages, only the bar. Input rstx refuses (larger than its limit) is reported there instead of a page.
- The page's stylesheet comes from the part, not from rstx: rstx's rules for Qt's rich text, with colours from the view's palette and KDE's colour scheme (boxes and code tinted from the background, notes in the scheme's active colour, warnings in its negative colour), rebuilt when the palette changes. rstx's own stylesheet has colours for a light background only. Code is highlighted by rstx with Pygments' short class names (`k`, `c1`, ...), in docutils' markup or, with Sphinx's directives, in Sphinx's; the stylesheet gives the tokens the colours of KSyntaxHighlighting's theme for the palette, as Kate's editor shows code. The page keeps the widget style's margin of a window's contents from the view's frame (10 pixels in Breeze), as a browser's 8 pixels keep a web page's; `QTextDocument`'s default of 4 would let the text touch the frame.
- Math is shown as its LaTeX source: rstx's HTML writer writes LaTeX by default, and Qt's rich text renders no MathML.

## KDE conventions

To make upstreaming possible from the start:
- CMake with ECM and KF6, following KDE's coding and packaging conventions;
- REUSE-compliant SPDX headers in every file;
- messages in the translation domain `rstxpart`, extracted by `src/Messages.sh` for KDE's translation system (scripty), which also translates the plugin's metadata and AppStream file; the build installs the catalogues in `po/` when there are any;
- LGPL-2.1-or-later, the usual license for KDE plugins (rstx's MIT option is compatible with it).

Long-term, the KPart is proposed to KDE (invent.kde.org, KDE review process).

## Roadmap

| Scope | Done when |
|---|---|
| CMake/ECM skeleton, CI against an installed rstx, REUSE | Builds against a released rstx on Linux |
| `ReadOnlyPart` rendering through `QTextBrowser`, reload on change | Kate's Preview shows live `.rst` |
| Sandboxed file insertion, Sphinx-subset option, error display | `raw` and `include` outside the document's directory are blocked |
| KDE review, packaging | Accepted on invent.kde.org |

## Open questions

- Whether a WebEngine mode (full CSS, math rendered with MathJax) is worth its weight.

## Testing

- Autotests (`ctest`): the renderer (Qt profile, dialects, `raw` and files outside the document's directory refused) and the part loaded as a plugin (files, streams, scrolling, links, images, messages, settings, find), the latter on Qt's offscreen platform.
- CI builds with warnings as errors and runs the tests in a Fedora container (Ubuntu's runners have no KDE Frameworks 6) against the release archive of the oldest supported rstx, checked against its SHA-256; it also checks REUSE compliance and the workflows with zizmor.
- Manual check: open an `.rst` file in Kate's Preview sidebar, edit it and watch the preview update; check that `raw` and `include` outside the document's directory are blocked.
