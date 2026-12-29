"""JSON files that people can read: short lists and objects stay in one line."""
import json


def _text(value, indent):
    line = json.dumps(value, ensure_ascii=False)
    if len(line) + indent <= 140 or not isinstance(value, (dict, list)) or not value:
        return line
    space = " " * (indent + 2)
    if isinstance(value, dict):
        rows = [f"{json.dumps(str(key))}: {_text(one, indent + 2)}" for key, one in value.items()]
        return "{\n" + ",\n".join(space + row for row in rows) + "\n" + " " * indent + "}"
    if all(isinstance(one, (int, float)) for one in value):
        rows = [", ".join(map(str, value[i:i + 30])) for i in range(0, len(value), 30)]
    else:
        rows = [_text(one, indent + 2) for one in value]
    return "[\n" + ",\n".join(space + row for row in rows) + "\n" + " " * indent + "]"


def write_json(path, value):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(_text(value, 0) + "\n", encoding="utf-8")


def read_json(path):
    return json.loads(path.read_text(encoding="utf-8"))
