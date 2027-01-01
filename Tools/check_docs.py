"""Check local Markdown links and release headings without UE or game data."""
from pathlib import Path
import re
import sys
from urllib.parse import unquote


ROOT = Path(__file__).resolve().parents[1]
RELEASE_DOCS = ("README.md", "PROJECT_STATE.md", "CHANGELOG.md", "ROADMAP.md")
VERSION = re.compile(r"^#+ +.*?\b(\d+\.\d+\.\d+)\b", re.MULTILINE)
LINK = re.compile(r'\]\(([^\s)]+)(?: +"[^"]*")?\)')


def headings(text):
    """GitHub-style fragments for the project's plain ATX headings."""
    for title in re.findall(r"^#{1,6} +(.+)$", text, re.MULTILINE):
        yield re.sub(r"[^\w -]", "", title.strip().lower()).replace(" ", "-")


def links(text):
    fence = None
    for number, line in enumerate(text.splitlines(), 1):
        marker = line.lstrip()[:3]
        if marker in ("```", "~~~"):
            if fence is None:
                fence = marker
            elif fence == marker:
                fence = None
        elif not fence:
            for dest in LINK.findall(re.sub(r"`[^`]*`", "", line)):
                if not dest.startswith(("https://", "http://", "mailto:")):
                    yield number, dest


def check(root):
    root = root.resolve()
    files = [*root.glob("*.md"), *(root / "Docs").rglob("*.md")]
    pages = {path: path.read_text(encoding="utf-8-sig") for path in files}
    anchors = {path: set(headings(text)) for path, text in pages.items()}
    config = (root / "Config/DefaultGame.ini").read_text(encoding="utf-8-sig")
    release = re.search(r"^ProjectVersion=(\S+)", config, re.MULTILINE)
    if not release:
        yield "Config/DefaultGame.ini: missing ProjectVersion"
    else:
        for doc in RELEASE_DOCS:
            found = VERSION.search(pages.get(root / doc, ""))
            if not found or found[1] != release[1]:
                yield f"{doc}: expected first release heading for {release[1]}"

    # Commands in the current navigation table must still be discoverable
    # in the game. Historical guides may document retired switches.
    index = root / "Docs/Index.md"
    flags = set(re.findall(r"-(Eden[A-Za-z0-9_]+)", pages.get(index, "")))
    if flags:
        for path in (root / "Source/ProjectEden").rglob("*.cpp"):
            flags.difference_update(re.findall(r'"(Eden\w+)"', path.read_text(encoding="utf-8-sig")))
        for flag in sorted(flags):
            yield f"Docs/Index.md: -{flag} missing from game sources"

    for path, text in pages.items():
        for line, dest in links(text):
            name, _, fragment = unquote(dest).partition("#")
            ref = f"{path.relative_to(root)}:{line}: {dest}"
            if Path(name).anchor or ":" in name:
                yield f"{ref} must be relative"
                continue
            target = (path.parent / name).resolve() if name else path
            if not target.is_relative_to(root) or not target.exists():
                yield f"{ref} missing from repository"
            elif fragment and target in anchors and fragment not in anchors[target]:
                yield f"{ref} unknown heading"


if __name__ == "__main__":
    errors = sorted(check(ROOT))
    for message in errors:
        print(message, file=sys.stderr)
    print(f"EDEN_DOCS {'FAIL' if errors else 'PASS'} errors={len(errors)}")
    sys.exit(bool(errors))
