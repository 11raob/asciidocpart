# AsciiDoc KPart

A KDE Frameworks 6 `KParts::ReadOnlyPart` plugin that renders AsciiDoc documents in Kate's **Document Preview** toolview using Asciidoctor.

**Version:** 0.2.0
**License:** LGPL-2.1-or-later
**Copyright:** © 2026 Richard Bennett

## Features

- Render AsciiDoc documents as HTML using Asciidoctor.
- Preview unsaved changes directly in Kate.
- Support document-relative images and included AsciiDoc files.
- Update previews automatically using a 500 ms debounce interval.
- Run Asciidoctor asynchronously to keep Kate responsive.
- Cancel obsolete rendering processes when documents change.
- Enforce an eight-second rendering timeout.
- Display Asciidoctor errors and warnings.
- Detect missing local image files and report their resolved paths.
- Copy selected preview content using the standard Copy action.
- Follow KDE's light and dark color schemes.
- Recognize `.adoc`, `.asciidoc`, and `.ad` documents through MIME registration.

## Requirements

### Build dependencies

- C++17-compatible compiler
- CMake 3.20 or newer
- KDE Extra CMake Modules (ECM) 6.3 or newer
- Qt 6.7 or newer, including Qt Widgets
- KDE Frameworks 6.3 or newer, including KParts
- Ninja or another supported CMake build system

### Runtime dependencies

- Asciidoctor, available as the `asciidoctor` executable on `PATH`
- KDE Frameworks 6 KParts
- Qt 6 Widgets
- Kate with its Document Preview plugin enabled

The implementation has been developed and tested on CachyOS with KDE Plasma, Kate 26.08.3, and KDE Frameworks 6.

## Building and installing

The following instructions install the plugin into the current user's local directory rather than modifying the system Kate installation.

```sh
cmake -S . -B build -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX="$HOME/.local"

cmake --build build
cmake --install build
```

Update the user's MIME database:

```sh
update-mime-database "$HOME/.local/share/mime"
```

On the development system, the KPart is installed at:

```text
~/.local/lib/plugins/kf6/parts/asciidocpart.so
```

The exact installation directory depends on KDE's CMake installation settings.

## Using the KPart in Kate

1. Launch Kate with the local KPart plugin directory available through `QT_PLUGIN_PATH`, if that directory is not already part of Qt's plugin search path.
2. Open an AsciiDoc document.
3. Enable **View → Tool Views → Document Preview**.
4. Enable automatic preview updates using the Document Preview toolview's update control.

For example:

```sh
env QT_PLUGIN_PATH="$HOME/.local/lib/plugins" \
    kate --startanon example.adoc
```

If Kate is already running, close the existing instance before testing newly built plugins. Otherwise, a new invocation may reuse an existing process.

### Kate compatibility patch

The project includes:

```text
patches/kate-26.08.3-document-url.patch
```

This patch changes Kate 26.08.3's Document Preview plugin so that streamed content is associated with the original document URL rather than a synthetic `ktexteditorpreview:` URL.

Preserving the original document URL allows this KPart to resolve relative images and other document resources correctly while receiving unsaved source text through the streaming API.

The patch is intended for the corresponding Kate source version. It is **not automatically installed** by the KPart's CMake build.

To apply it to an unmodified Kate 26.08.3 source tree:

```sh
cd /path/to/kate-26.08.3
patch -p1 < /path/to/asciidocpart/patches/kate-26.08.3-document-url.patch
```

The patched Kate Document Preview plugin must then be rebuilt and made available to Kate.

**Compatibility note:** KDE's upstream Kate implementation already passes the original document URL to the KPart's `openStream()` method, allowing relative resources to resolve correctly. This behavior was introduced by KDE's fix for [bug 433619](https://bugs.kde.org/show_bug.cgi?id=433619).

The included patch is retained solely for compatibility with unmodified Kate 26.08.3 installations that use the older synthetic `ktexteditorpreview:` URL. It is not required for Kate versions containing KDE's upstream fix and must not be applied to those versions.

For unsaved documents that have never been assigned a filesystem URL, relative-resource resolution remains a limitation.

## Rendering behavior

The KPart invokes Asciidoctor as an external process using the document's directory as the working directory and base directory.

The renderer uses options equivalent to:

```sh
asciidoctor --safe-mode=safe --embedded \
    -a showtitle \
    -B /path/to/document-directory \
    -o - -
```

AsciiDoc source is supplied through standard input. Generated HTML is read from standard output, and diagnostics are read from standard error.

Rendering runs asynchronously through Qt's `QProcess`.

A 500 ms debounce interval reduces unnecessary rendering during rapid editing. Obsolete processes are canceled, and a rendering process that exceeds eight seconds is terminated.

## Relative resources

For saved AsciiDoc documents, the KPart resolves relative resources using the source document's directory.

For example:

```asciidoc
= Example Document
:imagesdir: images

image::diagram.png[Example diagram]

include::snippets/introduction.adoc[]
```

The image and included document are resolved relative to the appropriate source and Asciidoctor base-directory settings.

Local image references are also examined after HTML generation. References to nonexistent local files produce warnings in the preview.

Remote image URLs and embedded image data are not currently checked by the missing-file diagnostic mechanism.

## Diagnostics and error handling

The KPart displays rendering diagnostics alongside the document preview.

Supported diagnostic scenarios include:

- Missing included files reported by Asciidoctor
- Malformed AsciiDoc structures reported by Asciidoctor
- Missing local image files detected by the KPart
- Failure to launch the Asciidoctor executable
- Nonzero Asciidoctor exit status
- Rendering timeouts

Recoverable warnings do not prevent the remainder of a document from rendering.

## Appearance

The preview uses Qt's `QTextBrowser` and inherits the application's Qt/KDE appearance settings.

Both KDE Breeze Light and Breeze Dark color schemes have been tested.

There is currently no separate configuration dialog. The rendering debounce and timeout values are built-in defaults.

## Limitations

- `QTextBrowser` does not implement the complete HTML and CSS feature set of a modern web browser.
- Advanced Asciidoctor styling may not render identically to a browser-based preview.
- Relative resources require a suitable source-document URL.
- Missing-image detection currently examines ordinary text blocks; detection in nested structures such as tables requires further validation.
- Remote image availability is not checked.
- The Kate 26.08.3 compatibility patch is maintained separately from the KPart.
- Only KDE/Kate environments have been tested so far.

## Testing

The development test suite has exercised:

- Basic AsciiDoc rendering
- Relative images and included files
- Automatic preview of unsaved edits
- Rich-text copying
- Rapid editing and rendering debounce
- Missing includes, images, and malformed source blocks
- Asciidoctor startup failures
- Rendering timeouts
- Process cancellation and cleanup
- Kate shutdown during active rendering
- KDE light- and dark-theme compatibility

These tests have been performed manually. Automated regression tests are a potential future enhancement.

## Regression tests

Manual regression tests are provided under
[`tests/relative-path/`](tests/relative-path/).

The test documents cover relative images, included AsciiDoc content,
automatic preview of unsaved edits, and rendering diagnostics.

See [Regression Test Instructions](tests/relative-path/README.md)
for instructions and expected results.

## Project status

Version 0.2.0 is a functional development implementation undergoing packaging and final validation.

The project is intended for eventual public release and possible submission for consideration by the KDE Kate developers.

### KDE upstream proposal

AsciiDoc preview support has been proposed to KDE Kate:

[KDE Bugzilla #529655](https://bugs.kde.org/show_bug.cgi?id=529655)

## License

The AsciiDoc KPart source is licensed under the **GNU Lesser General Public License, version 2.1 or later** (`LGPL-2.1-or-later`).

See [LICENSE](LICENSE) for the license text.

The separately supplied Kate compatibility patch modifies upstream KDE code and retains the applicable upstream licensing terms, including `LGPL-2.0-or-later` for `kpartview.cpp`.
