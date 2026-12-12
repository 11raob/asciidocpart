# AsciiDoc KPart — Regression Tests

These test documents exercise the AsciiDoc KPart's rendering, resource resolution, and diagnostics.

## Relative-resource test

Open `relative-path-test.adoc` in Kate with the AsciiDoc KPart installed and Document Preview enabled.

Verify that:

- The blue **KPart image OK** banner appears.
- The *Origins (included)* section renders.
- Unsaved edits to the main document update the preview automatically.

Changes made directly to included files may require manually refreshing the preview.

## Error-handling test

Open `error-test.adoc`.

Verify that the preview reports:

- A missing included file (`ERROR`).
- A missing local image (`WARNING`).
- An unterminated source block (`WARNING`).

These errors are intentional. The document should remain renderable, and Kate should remain responsive.

## Running the tests

From the repository root:

```sh
env QT_PLUGIN_PATH="$HOME/.local/lib/plugins" \
    kate --startanon tests/relative-path/relative-path-test.adoc
```

These are manual regression tests. They do not require rebuilding the KPart after installation.
