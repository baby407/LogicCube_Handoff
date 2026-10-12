#!/usr/bin/env python3
"""Regenerate CURRENT_MANIFEST.json from tracked and non-ignored files."""

from __future__ import annotations

import hashlib
import json
import subprocess
from datetime import datetime
from pathlib import Path


REPOSITORY_ROOT = Path(__file__).resolve().parents[2]
MANIFEST_PATH = REPOSITORY_ROOT / "CURRENT_MANIFEST.json"


def repository_files() -> list[Path]:
    result = subprocess.run(
        ["git", "ls-files", "-z", "--cached", "--others", "--exclude-standard"],
        cwd=REPOSITORY_ROOT,
        check=True,
        capture_output=True,
    )
    relative_paths = {
        Path(raw.decode("utf-8"))
        for raw in result.stdout.split(b"\0")
        if raw and raw.decode("utf-8") != MANIFEST_PATH.name
    }
    return sorted(relative_paths, key=lambda path: path.as_posix())


def sha256(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as source:
        for chunk in iter(lambda: source.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def normalized_text_hash(path: Path) -> dict[str, str]:
    """Preserve portable text integrity across Windows and Unix checkouts."""
    data = path.read_bytes()
    if b"\x00" in data:
        return {}
    try:
        text = data.decode("utf-8")
    except UnicodeDecodeError:
        return {}
    normalized = text.replace("\r\n", "\n").encode("utf-8")
    return {"normalized_sha256": hashlib.sha256(normalized).hexdigest()}


def main() -> None:
    files = []
    for relative_path in repository_files():
        absolute_path = REPOSITORY_ROOT / relative_path
        if not absolute_path.is_file():
            continue
        files.append(
            {
                "path": relative_path.as_posix(),
                "size": absolute_path.stat().st_size,
                "sha256": sha256(absolute_path),
                **normalized_text_hash(absolute_path),
            }
        )

    manifest = {
        "schema_version": 2,
        "generated_at": datetime.now().astimezone().date().isoformat(),
        "scope": (
            "All tracked and pending non-ignored repository files except "
            "CURRENT_MANIFEST.json and .git metadata. sha256 hashes raw working-tree "
            "bytes; normalized_sha256 additionally hashes UTF-8 text with LF line endings."
        ),
        "file_count": len(files),
        "files": files,
    }
    MANIFEST_PATH.write_text(
        json.dumps(manifest, ensure_ascii=False, indent=2) + "\n",
        encoding="utf-8",
    )


if __name__ == "__main__":
    main()
