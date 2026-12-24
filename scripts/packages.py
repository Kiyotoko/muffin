import xml.etree.ElementTree as ET
from pathlib import Path
import json


def parse_xml(meta: str):
    tree = ET.parse(meta)
    root = tree.getroot()
    title = root.find("DisplayName").text
    description = root.find("Description").text
    return (title, description)


def find_exes(data: Path):
    data = item / "data"
    if data.is_dir() and data.exists():
        exes = []
        for exe in data.rglob("**/*.exe"):
            if exe.is_file():
                exes.append(exe)
        return exes
    return None


apps = []
for item in Path('packages').iterdir():
    if item.is_dir():
        meta = item / "meta" / "package.xml"
        if meta.exists() and meta.is_file():
            (title, description) = parse_xml(meta)
            exes = find_exes(item)
            if exes is not None:
                if exes:
                    for exe in exes:
                        apps.append({
                            'name': item.name,
                            'title': title,
                            'description': description,
                            'program': exe.relative_to(item),
                            'args': []
                        })
                else:
                    apps.append({
                        'name': item.name,
                        'title': title,
                        'description': description,
                    })
print(json.dumps(apps))
