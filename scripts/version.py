#!/usr/bin/env python3
"""Versão da biblioteca: confere, troca e extrai as notas do CHANGELOG.

A versão fica em três arquivos, que precisam bater:
  - library.properties  (Arduino Library Manager)
  - library.json        (PlatformIO)
  - src/simpiot/config.h (SIMPIOT_VERSION, impressa no log ao iniciar)

Uso:
  python scripts/version.py check [--tag vX.Y.Z]
  python scripts/version.py bump X.Y.Z
  python scripts/version.py notes X.Y.Z

Sem dependências além do Python 3, que o PlatformIO já instala.
"""

from __future__ import annotations

import datetime
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
PROPERTIES = ROOT / "library.properties"
MANIFEST = ROOT / "library.json"
CONFIG = ROOT / "src" / "simpiot" / "config.h"
CHANGELOG = ROOT / "CHANGELOG.md"

SEMVER = re.compile(r"^(\d+)\.(\d+)\.(\d+)$")
PROPERTIES_RE = re.compile(r"^version=(.*)$", re.MULTILINE)
CONFIG_RE = re.compile(r'^#define SIMPIOT_VERSION "([^"]*)"', re.MULTILINE)
UNRELEASED = "## [Não lançado]"


def read(path: Path) -> str:
    return path.read_text(encoding="utf-8")


def write(path: Path, text: str) -> None:
    # newline="\n": o repositório usa LF, mesmo rodando no Windows.
    path.write_text(text, encoding="utf-8", newline="\n")


def versions() -> dict[str, str]:
    found: dict[str, str] = {}
    m = PROPERTIES_RE.search(read(PROPERTIES))
    found["library.properties"] = m.group(1).strip() if m else "(ausente)"
    found["library.json"] = str(json.loads(read(MANIFEST)).get("version", "(ausente)"))
    m = CONFIG_RE.search(read(CONFIG))
    found["src/simpiot/config.h"] = m.group(1) if m else "(ausente)"
    return found


def parse(version: str) -> tuple[int, int, int]:
    m = SEMVER.match(version)
    if not m:
        fail(f"versão inválida: {version!r} (use X.Y.Z)")
    return int(m.group(1)), int(m.group(2)), int(m.group(3))


def fail(message: str) -> None:
    print(f"erro: {message}", file=sys.stderr)
    sys.exit(1)


def cmd_check(args: list[str]) -> None:
    found = versions()
    for name, value in found.items():
        print(f"{name}: {value}")
    distinct = set(found.values())
    if len(distinct) != 1:
        fail("as versões não batem; use `python scripts/version.py bump X.Y.Z`")
    current = distinct.pop()
    parse(current)

    if args:
        if len(args) != 2 or args[0] != "--tag":
            fail("uso: check [--tag vX.Y.Z]")
        tag = args[1]
        if tag != f"v{current}":
            fail(f"a tag {tag} não corresponde à versão {current} (esperado v{current})")
        if f"## [{current}]" not in read(CHANGELOG):
            fail(f"o CHANGELOG não tem a seção ## [{current}]")
    print(f"ok: {current}")


def cmd_bump(args: list[str]) -> None:
    if len(args) != 1:
        fail("uso: bump X.Y.Z")
    new = args[0]
    found = versions()
    if len(set(found.values())) != 1:
        fail("as versões atuais não batem; corrija antes de subir (veja `check`)")
    current = next(iter(found.values()))
    if parse(new) <= parse(current):
        fail(f"{new} precisa ser maior que a versão atual ({current})")

    text = read(PROPERTIES)
    write(PROPERTIES, PROPERTIES_RE.sub(f"version={new}", text, count=1))

    text = read(MANIFEST)
    text, n = re.subn(r'("version"\s*:\s*")[^"]*(")', rf"\g<1>{new}\g<2>", text, count=1)
    if n != 1:
        fail("library.json sem o campo version")
    write(MANIFEST, text)

    text = read(CONFIG)
    write(CONFIG, CONFIG_RE.sub(f'#define SIMPIOT_VERSION "{new}"', text, count=1))

    log = read(CHANGELOG)
    if UNRELEASED not in log:
        fail(f"o CHANGELOG não tem a seção {UNRELEASED} com o que muda nesta versão")
    today = datetime.date.today().isoformat()
    write(CHANGELOG, log.replace(UNRELEASED, f"{UNRELEASED}\n\n## [{new}] - {today}", 1))

    print(f"{current} -> {new}. Revise o CHANGELOG, faça o commit e crie a tag v{new}.")


def cmd_notes(args: list[str]) -> None:
    if len(args) != 1:
        fail("uso: notes X.Y.Z")
    version = args[0].lstrip("v")
    lines = read(CHANGELOG).splitlines()
    start = next((i for i, l in enumerate(lines) if l.startswith(f"## [{version}]")), None)
    if start is None:
        fail(f"o CHANGELOG não tem a seção ## [{version}]")
    end = next((i for i in range(start + 1, len(lines)) if lines[i].startswith("## [")), len(lines))
    print("\n".join(lines[start + 1 : end]).strip())


COMMANDS = {"check": cmd_check, "bump": cmd_bump, "notes": cmd_notes}

if __name__ == "__main__":
    # Acentos no console do Windows (cp1252) e nas notas do release.
    for stream in (sys.stdout, sys.stderr):
        if hasattr(stream, "reconfigure"):
            stream.reconfigure(encoding="utf-8")
    if len(sys.argv) < 2 or sys.argv[1] not in COMMANDS:
        print(__doc__.strip())
        sys.exit(2)
    COMMANDS[sys.argv[1]](sys.argv[2:])
