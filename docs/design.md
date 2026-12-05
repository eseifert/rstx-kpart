# rstx-kpart design

The scope and design of `rstxpart`, the reStructuredText preview KPart. The library side (parser, writers, C ABI, security model) is described in [rstx's design document](https://github.com/eseifert/rstx/blob/main/docs/design.md).

## Goal

Kate's Preview plugin shows live previews of documents through KParts. For Markdown it uses KDE's markdownpart; there is nothing comparable for reStructuredText. `rstxpart` fills that gap, using rstx to parse and render, so the preview is fast, safe on untrusted files, and docutils-compatible.

## Design

- A Qt6/KF6 KParts `ReadOnlyPart` for the MIME type `text/x-rst`, modelled on markdownpart.
- Rendering goes through a `QTextBrowser`, using rstx's HTML writer with its Qt rich-text profile. This is lightweight and needs no WebEngine. A WebEngine mode for full CSS and math may follow later.
- rstx is found with `find_package(rstx)` (or pkg-config) and used only through its C ABI (`rstx.h`), so the KPart needs no Rust toolchain and works with distribution packages of librstx.
- Safe defaults for previewing arbitrary files: `raw` stays disabled, and file insertion (`include` and similar) goes through a resolver sandboxed to the document's directory. rstx never accesses the network.
- The single-document Sphinx subset is enabled by default, since most real-world `.rst` files are Sphinx-flavoured; cross-document references render as unresolved links.

## KDE conventions

To make upstreaming possible from the start:
- CMake with ECM and KF6, following KDE's coding and packaging conventions;
- REUSE-compliant SPDX headers in every file;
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

- Math: `QTextBrowser` renders neither MathML nor MathJax, so how the preview shows `math` directives and roles depends on how rstx's HTML writer renders math, which rstx has not decided yet (MathML generated from LaTeX, or leaving it to MathJax). Possible answers for the rich-text view are rendered images, the LaTeX source as a fallback, or the later WebEngine mode.

## Testing

- Build with CMake against an installed rstx (`cargo cinstall` into a prefix in CI).
- Manual check: open an `.rst` file in Kate's Preview sidebar, edit it and watch the preview update; check that `raw` and `include` outside the document's directory are blocked.
