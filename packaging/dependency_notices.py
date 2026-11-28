"""Copy licenses from the actual resolved host packages into the install tree."""

import json
from pathlib import Path
import shutil
import sys


def copy_notices(graph_file: Path, target: Path) -> None:
    nodes = json.loads(graph_file.read_text(encoding='utf-8'))['graph']['nodes']
    target.mkdir(parents=True, exist_ok=True)
    for dependency in nodes.values():
        name = dependency.get('name')
        folder = dependency.get('package_folder')
        if dependency.get('context') != 'host' or not name or name == 'gtest' or not folder:
            continue
        notices = Path(folder) / 'licenses'
        if notices.is_dir():
            shutil.copytree(notices, target / name, dirs_exist_ok=True)
    hazel = Path(__file__).resolve().parents[1] / 'extern' / 'Hazel' / 'LICENSE'
    shutil.copyfile(hazel, target / 'Hazel-LICENSE')


if __name__ == '__main__':
    copy_notices(Path(sys.argv[1]), Path(sys.argv[2]))
