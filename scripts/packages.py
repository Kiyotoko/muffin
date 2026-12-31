import xml.etree.ElementTree as ET
from typing import Dict, Generator, Tuple, List, Optional
from pathlib import Path
import json


def parse_xml(meta: Path) -> Tuple[Optional[str], Optional[str]]:
    """Parses the title and description from a Qt package meta."""
    tree = ET.parse(meta)
    root = tree.getroot()
    node = root.find("DisplayName")
    title = None if node is None else node.text
    node = root.find("Description")
    description = None if node is None else node.text
    return (title, description)


def find_exes(item: Path) -> Optional[List[Path]]:
    data = item / "data"
    if not data.is_dir() or not data.exists():
        return None

    exes = []
    for exe in data.rglob("**/*.exe"):
        if exe.is_file():
            exes.append(exe.relative_to(data))
    return exes


def read_item(item: Path) -> Generator[Dict]:
    meta = item / "meta" / "package.xml"
    if not meta.exists() or not meta.is_file():
        return

    title, description = parse_xml(meta)
    exes = find_exes(item)
    # data folder does not exists
    if exes is None:
        return

    if exes:
        # at least one executable was found
        for exe in exes:
            yield {
                "name": item.name,
                "title": title,
                "description": description,
                "program": f".\\{exe}",
                "args": [],
            }
    else:
        yield {
            "name": item.name,
            "title": title,
            "description": description,
        }


apps: List[Dict] = []
for item in Path("packages").iterdir():
    if item.is_dir():
        apps.extend(read_item(item))

print(json.dumps(apps))
