# Adapted from niri's docs/hooks/shortcodes.py (MIT).
# Converts <sup>Since: X</sup> / <sup>Until: X</sup> into MUZUwm release badges.
from __future__ import annotations

import re
from re import Match

REPO_RELEASES_URL = "https://github.com/peachyX86SABE7/MUZUwm/releases/tag"
# MUZUwm git tags have no 'v' prefix (e.g. 0.4.0, 0.5.16, 5.0.445720).
_NUMERIC_TAG_RE = re.compile(r"^\d+\.\d+(?:\.\d+)*$")


_SUP_RE = re.compile(r"<sup>(Until|Since): (.*?)</sup>", flags=re.I | re.M)
# Match fenced code blocks (``` or ~~~) and inline code spans so examples stay untouched.
_CODE_SPAN_RE = re.compile(
    r"(^```[\s\S]*?^```|^~~~[\s\S]*?^~~~|`[^`\n]+`)",
    flags=re.M,
)


def on_page_markdown(markdown: str, *, page, config, files) -> str:
    def replace(match: Match[str]) -> str:
        preposition, version = match.group(1), match.group(2).strip()
        return _badge_for_version(preposition, version)

    parts = _CODE_SPAN_RE.split(markdown)
    for i in range(0, len(parts), 2):
        parts[i] = _SUP_RE.sub(replace, parts[i])
    return "".join(parts)


def _badge_for_version(preposition: str, version: str) -> str:
    if version.lower() == "next release":
        return f'<span class="badge-next-release">{preposition}: {version}</span>'
    if _NUMERIC_TAG_RE.match(version):
        path = f"{REPO_RELEASES_URL}/{version}"
        return f'<span class="badge">[{preposition}: {version}]({path})</span>'
    # Untagged labels such as "LTS 5.20" stay unlinked to avoid 404s.
    return f'<span class="badge">{preposition}: {version}</span>'
