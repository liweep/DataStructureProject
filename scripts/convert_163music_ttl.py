#!/usr/bin/env python3
"""
将 163music TTL 数据集转换为项目 CSV。

输入 TTL 中与歌曲相关的谓词只有：
- ns1:name        歌名
- ns1:sungBy      歌手 URI（通过 artist 块的 ns1:name 解析歌手名）
- ns1:containedInAlbum / containedInPlaylist / lyric / similarTo（本 CSV 不使用）

TTL 中没有发行日期和时长，因此：
- release_date 由歌曲 URI 的 SHA-1 稳定派生到 1990-01-01..2025-12-31
- duration_sec 由歌曲 URI 的 SHA-1 稳定派生到 60..600 秒
这两列是测试数据派生字段，不是真实元数据，报告中必须注明。

输出：
- data/songs_163music.csv   全量 CSV
- data/sample_songs.csv     前 50 行样例，供仓库保留

CSV 字段固定为：
id,title,artist,release_date,duration_sec
"""

from __future__ import annotations

import argparse
import csv
import hashlib
import re
from datetime import date, timedelta
from pathlib import Path

BLOCK_SPLIT = re.compile(r"\n\s*\n")
SUBJECT_RE = re.compile(r"^\s*<([^>]+)>")
NAME_RE = re.compile(r'(?:^|[\s;])ns1:name\s+"((?:[^"\\]|\\.)*)"', re.S)
SUNG_BY_RE = re.compile(r"ns1:sungBy\s+([\s\S]*?)(?=\s+ns1:|\s*$)", re.S)
URI_RE = re.compile(r"<([^>]+)>")

DATE_START = date(1990, 1, 1)
DATE_END = date(2025, 12, 31)
DATE_DAYS = (DATE_END - DATE_START).days + 1

HEADER = ["id", "title", "artist", "release_date", "duration_sec"]


def unescape_turtle(value: str) -> str:
    """处理 Turtle 字符串中常见的转义。"""

    def repl(match: re.Match[str]) -> str:
        esc = match.group(1)
        if esc == "n":
            return "\n"
        if esc == "r":
            return "\r"
        if esc == "t":
            return "\t"
        if esc == '"':
            return '"'
        if esc == "\\":
            return "\\"
        if esc.startswith("u") and len(esc) == 5:
            return chr(int(esc[1:], 16))
        if esc.startswith("U") and len(esc) == 9:
            return chr(int(esc[1:], 16))
        return esc

    return re.sub(r"\\(u[0-9a-fA-F]{4}|U[0-9a-fA-F]{8}|.)", repl, value)


def clean_field(value: str, max_bytes: int = 127) -> str:
    """清理 CSV 字段：去换行、逗号、引号，并按 UTF-8 字节截断。"""
    value = value.replace("\r", " ").replace("\n", " ").replace("\t", " ")
    value = value.replace(",", "，").replace('"', "'")
    value = re.sub(r"\s+", " ", value).strip()
    raw = value.encode("utf-8")
    if len(raw) <= max_bytes:
        return value
    raw = raw[:max_bytes]
    while raw:
        try:
            return raw.decode("utf-8")
        except UnicodeDecodeError:
            raw = raw[:-1]
    return ""


def stable_number(uri: str, salt: str) -> int:
    digest = hashlib.sha1((uri + "|" + salt).encode("utf-8")).hexdigest()
    return int(digest[:16], 16)


def derive_release_date(uri: str) -> int:
    offset = stable_number(uri, "release_date") % DATE_DAYS
    day = DATE_START + timedelta(days=offset)
    return int(f"{day.year:04d}{day.month:02d}{day.day:02d}")


def derive_duration(uri: str) -> int:
    # 60..600 秒，推导值稳定可复现，但不是真实时长。
    return 60 + stable_number(uri, "duration_sec") % 541


def parse_blocks(text: str) -> tuple[dict[str, str], list[tuple[str, str]]]:
    artist_names: dict[str, str] = {}
    music_blocks: list[tuple[str, str]] = []

    for block in BLOCK_SPLIT.split(text):
        if not block.strip():
            continue
        subject_match = SUBJECT_RE.match(block)
        if not subject_match:
            continue
        subject = subject_match.group(1)
        if "/artist/" in subject:
            name_match = NAME_RE.search(block)
            if name_match:
                artist_names[subject] = clean_field(
                    unescape_turtle(name_match.group(1))
                )
        elif "/music/" in subject:
            music_blocks.append((subject, block))

    return artist_names, music_blocks


def convert(input_path: Path, output_path: Path, sample_path: Path, sample_size: int) -> dict[str, int]:
    text = input_path.read_text(encoding="utf-8", errors="replace")
    artist_names, music_blocks = parse_blocks(text)

    rows: list[tuple[str, str, str, int, int]] = []
    seen_ids: set[str] = set()
    duplicate_ids = 0
    unknown_title = 0
    unknown_artist = 0

    for subject, block in music_blocks:
        original_id = subject.rsplit("/", 1)[-1]
        if not original_id.isdigit():
            continue
        if original_id in seen_ids:
            duplicate_ids += 1
            continue
        seen_ids.add(original_id)

        name_match = NAME_RE.search(block)
        if name_match:
            title = clean_field(unescape_turtle(name_match.group(1)))
        else:
            title = f"未知歌名_{original_id}"
            unknown_title += 1

        artists: list[str] = []
        sung_by_match = SUNG_BY_RE.search(block)
        if sung_by_match:
            for artist_uri in URI_RE.findall(sung_by_match.group(1)):
                artists.append(artist_names.get(artist_uri, "未知歌手"))
        artist = clean_field("/".join(artists)) if artists else "未知歌手"
        if artist == "未知歌手":
            unknown_artist += 1

        rows.append(
            (
                original_id,
                title,
                artist,
                derive_release_date(subject),
                derive_duration(subject),
            )
        )

    rows.sort(key=lambda row: int(row[0]))
    numbered_rows = [
        (new_id, title, artist, release_date, duration_sec)
        for new_id, (_, title, artist, release_date, duration_sec) in enumerate(rows, 1)
    ]

    output_path.parent.mkdir(parents=True, exist_ok=True)
    with output_path.open("w", encoding="utf-8", newline="") as handle:
        writer = csv.writer(handle, lineterminator="\n")
        writer.writerow(HEADER)
        for row in numbered_rows:
            writer.writerow(row)

    sample_path.parent.mkdir(parents=True, exist_ok=True)
    sample_candidates = [row for row in numbered_rows if row[2] != "未知歌手"]
    if len(sample_candidates) < sample_size:
        chosen_ids = {row[0] for row in sample_candidates}
        sample_candidates.extend(
            row for row in numbered_rows if row[0] not in chosen_ids
        )
    with sample_path.open("w", encoding="utf-8", newline="") as handle:
        writer = csv.writer(handle, lineterminator="\n")
        writer.writerow(HEADER)
        for row in sample_candidates[:sample_size]:
            writer.writerow(row)

    return {
        "music_blocks": len(music_blocks),
        "rows": len(rows),
        "artists": len(artist_names),
        "duplicate_ids": duplicate_ids,
        "unknown_title": unknown_title,
        "unknown_artist": unknown_artist,
    }


def main() -> int:
    parser = argparse.ArgumentParser(description="163music TTL -> 项目 CSV")
    parser.add_argument(
        "--input",
        default=r"D:\02-Cache\01-DataStructure-2\文档\163music_hy_hot-音乐数据集.ttl",
    )
    parser.add_argument(
        "--output",
        default=r"D:\02-Cache\01-DataStructure-2\DataStructureProject\data\songs_163music.csv",
    )
    parser.add_argument(
        "--sample",
        default=r"D:\02-Cache\01-DataStructure-2\DataStructureProject\data\sample_songs.csv",
    )
    parser.add_argument("--sample-size", type=int, default=50)
    args = parser.parse_args()

    stats = convert(
        Path(args.input),
        Path(args.output),
        Path(args.sample),
        args.sample_size,
    )
    print("转换完成")
    for key, value in stats.items():
        print(f"{key}={value}")
    print(f"output={args.output}")
    print(f"sample={args.sample}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
