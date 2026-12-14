"""Localization helper for the Game target. Plain Python, run from the project root (not inside the editor).

    python MCPTools/loc.py run                      gather, import PO, compile locres; report errors
    python MCPTools/loc.py todo [--all] [--same]    list untranslated entries
    python MCPTools/loc.py apply <file.json> [--overwrite] [--dry]    {msgctxt: translation} into the PO
    python MCPTools/loc.py lint                     C++ text that gather cannot see
"""
import argparse
import json
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
ENGINE_VERSION = json.loads((ROOT / "KBS.uproject").read_text(encoding="utf-8-sig"))["EngineAssociation"]
EDITOR_CMD = Path(f"E:/lib/epic/ue/UE_{ENGINE_VERSION}/Engine/Binaries/Win64/UnrealEditor-Cmd.exe")
LOC_DIR = ROOT / "Content/Localization/Game"
SOURCE_DIR = ROOT / "Source/KBS"
# Engine ensure unrelated to localization; it is also what makes the exit code unreliable.
# The ensure comes from ConsoleManager.cpp; its callstack lines are dropped with it.
NOISE = ("LogOutputDevice: Error:", "r.Mobile.VirtualTextures")
ESCAPES = {"\\": "\\\\", '"': '\\"', "\n": "\\n", "\r": "\\r", "\t": "\\t"}


def po_path(culture):
    return LOC_DIR / culture / "Game.po"


def unescape(text):
    codes = {"n": "\n", "r": "\r", "t": "\t"}
    return re.sub(r"\\(.)", lambda m: codes.get(m[1], m[1]), text)


def escape(text):
    return "".join(ESCAPES.get(c, c) for c in text)


def field(block, name):
    match = re.search(r'^%s "(.*)"$' % name, block, re.M)
    return None if match is None else match[1]


def placeholders(text):
    return sorted(re.findall(r"\{[^{}]*\}", text))


def read_blocks(culture):
    return po_path(culture).read_text(encoding="utf-8-sig").split("\n\n")


def entries(blocks):
    for index, block in enumerate(blocks):
        context = field(block, "msgctxt")
        if context is None:
            continue
        location = re.search(r"^#\. SourceLocation:\s*(.*)$", block, re.M)
        yield index, context, unescape(field(block, "msgid")), unescape(field(block, "msgstr")), location[1]


def editor_only_lines(lines):
    """Yields (number, line, editor-only): inside a WITH_EDITOR block or an IsDataValid body."""
    stack = []
    validating = False
    for number, line in enumerate(lines, 1):
        directive = line.strip()
        if directive.startswith("#if"):
            stack.append("WITH_EDITOR" in directive and "!WITH_EDITOR" not in directive)
        elif directive.startswith("#else") and stack:
            stack[-1] = False
        elif directive.startswith("#endif") and stack:
            stack.pop()
        if "::IsDataValid(" in line:
            validating = True
        yield number, line, validating or any(stack)
        if line.startswith("}"):
            validating = False


def is_editor_only(location, cache={}):
    match = re.match(r"(Source/.*)\((\d+)\)$", location)
    if match is None:
        return False
    if match[1] not in cache:
        lines = (ROOT / match[1]).read_text(encoding="utf-8-sig").splitlines()
        cache[match[1]] = {n for n, _, editor in editor_only_lines(lines) if editor}
    return int(match[2]) in cache[match[1]]


def short_location(location):
    return location.rsplit("/", 1)[-1].split(".", 1)[-1] if location.startswith("/") else location.rsplit("/", 1)[-1]


def run(args):
    command = [str(EDITOR_CMD), str(ROOT / "KBS.uproject"), "-run=GatherText",
               "-config=Config/Localization/Game.ini", "-unattended", "-nopause", "-nosplash",
               "-stdout", "-FullStdOutLogOutput"]
    result = subprocess.run(command, cwd=ROOT, capture_output=True, text=True, encoding="utf-8", errors="replace")
    log = result.stdout.splitlines()
    errors = [l for l in log if re.search(r"(Error|Fatal):", l) and not any(n in l for n in NOISE)]
    errors += [l for l in log if "Ensure condition failed" in l and "ConsoleManager.cpp" not in l]
    conflicts = [l for l in log if "LogGatherText" in l and "Warning:" in l]
    print("exit=%d errors=%d gather_warnings=%d" % (result.returncode, len(errors), len(conflicts)))
    for line in errors[:30] + conflicts[:10]:
        print("  " + line[:300])
    completed = [l for l in log if re.search(r"GatherText.*(completed|finished)", l, re.I)]
    for line in completed[-3:]:
        print(line[:300])
    if not completed:
        print("No completion line found; last log lines:")
        for line in log[-8:]:
            print("  " + line[:300])
    todo(argparse.Namespace(culture=args.culture, all=False, same=False, count=True))


def todo(args):
    rows, hidden = [], 0
    for _, context, source, target, location in entries(read_blocks(args.culture)):
        if target and not (args.same and target == source):
            continue
        if not args.all and is_editor_only(location):
            hidden += 1
            continue
        rows.append("%s\t%s\t%s" % (context, json.dumps(source, ensure_ascii=False), short_location(location)))
    print("%s: %d to translate, %d editor-only hidden" % (args.culture, len(rows), hidden))
    if not getattr(args, "count", False):
        print("\n".join(rows))


def apply(args):
    translations = json.loads(Path(args.file).read_text(encoding="utf-8-sig"))
    blocks = read_blocks(args.culture)
    pending = dict(translations)
    applied, refused = 0, []
    for index, context, source, target, _ in entries(blocks):
        if context not in pending:
            continue
        new = pending.pop(context)
        if not new:
            refused.append("%s: empty translation" % context)
        elif placeholders(new) != placeholders(source):
            refused.append("%s: placeholders %s != %s" % (context, placeholders(new), placeholders(source)))
        elif target and target != new and not args.overwrite:
            refused.append("%s: already translated as %s (--overwrite)" % (context, target))
        elif target != new:
            line = 'msgstr "%s"' % escape(new)
            blocks[index] = re.sub(r'^msgstr ".*"$', lambda _: line, blocks[index], count=1, flags=re.M)
            applied += 1
    refused += ["%s: no such msgctxt" % context for context in pending]
    if applied and not args.dry:
        po_path(args.culture).write_text("\n\n".join(blocks), encoding="utf-8-sig", newline="\n")
    print("%s: %d %s, %d refused" % (args.culture, applied, "would change" if args.dry else "written", len(refused)))
    for line in refused:
        print("  " + line)


def lint(args):
    found = []
    for path in sorted(SOURCE_DIR.rglob("*")):
        if path.suffix not in (".h", ".cpp"):
            continue
        for number, line, editor in editor_only_lines(path.read_text(encoding="utf-8-sig").splitlines()):
            if not editor and re.search(r"INVTEXT|FText::FromString|AsCultureInvariant", line):
                found.append("%s:%d: %s" % (path.relative_to(ROOT).as_posix(), number, line.strip()))
    print("%d candidates (numbers and separators are fine)" % len(found))
    print("\n".join(found))


def main():
    sys.stdout.reconfigure(encoding="utf-8")
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--culture", default="ru")
    commands = parser.add_subparsers(required=True)
    commands.add_parser("run").set_defaults(handler=run)
    todo_parser = commands.add_parser("todo")
    todo_parser.add_argument("--all", action="store_true", help="include editor-only texts")
    todo_parser.add_argument("--same", action="store_true", help="also list translations equal to the source")
    todo_parser.set_defaults(handler=todo)
    apply_parser = commands.add_parser("apply")
    apply_parser.add_argument("file")
    apply_parser.add_argument("--overwrite", action="store_true")
    apply_parser.add_argument("--dry", action="store_true")
    apply_parser.set_defaults(handler=apply)
    commands.add_parser("lint").set_defaults(handler=lint)
    args = parser.parse_args()
    args.handler(args)


if __name__ == "__main__":
    main()
