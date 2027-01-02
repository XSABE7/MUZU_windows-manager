# Documenting MUZUwm

MUZUwm's documentation lives in `docs/wiki/` and is modeled on [niri's docs setup](https://github.com/niri-wm/niri/tree/main/docs). It publishes to:

- GitHub Markdown preview inside `docs/wiki/`
- [The documentation site](https://peachyX86SABE7.github.io/MUZUwm/) (built with MkDocs Material + `mkdocs-static-i18n`)
- The GitHub Wiki (staged from English pages and `_Sidebar.md`, excluding `index*.md` and `*.th.md`)

## Local Preview with `uv`

From the `docs/` directory:

```sh
uv sync
uv run mkdocs serve
```

Then open the printed local URL. Run strict validation before opening a PR:

```sh
uv run mkdocs build --strict
```

## Conventions

### Bilingual Files (EN / TH)
- English pages use `<Page-Name>.md`.
- Thai pages use `<Page-Name>.th.md`.
- When adding a new page, register it in `docs/mkdocs.yaml` (`nav` + `nav_translations`) and in `docs/wiki/_Sidebar.md`.

### Relative Links
Always use relative `.md` links (e.g., `./FAQ.md` or `./Getting-Started.md#next-steps`). `mkdocs build --strict` verifies links and anchors.

### Admonitions (GitHub Alerts)
Use GitHub alert syntax so callouts render in both GitHub and MkDocs:

```markdown
> [!TIP]
> Helpful tip here.
```

### Version Badges
Write `<sup>Since: next release</sup>` or `<sup>Since: 0.5.16</sup>` (no `v` prefix for MUZUwm git tags). The hook `docs/hooks/shortcodes.py` turns them into styled badges.
