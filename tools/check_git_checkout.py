"""检查干净检出中的自研 C/H 字节、Git 属性及索引；不修改工作区或 Git 配置。"""
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
ATTRS = {
    "text": "set",
    "eol": "lf",
    "filter": "unset",
    "ident": "unset",
    "working-tree-encoding": "unset",
}


def git(*args, data=None):
    return subprocess.check_output(["git", *args], cwd=ROOT, input=data)


def records(data):
    return [record for record in data.split(b"\0") if record]


def source_path(path):
    return Path(path).suffix.lower() in (".c", ".h")


def head_files():
    result = {}
    for record in records(git("ls-tree", "-r", "-z", "HEAD", "--", "src", "tests")):
        meta, raw = record.split(b"\t", 1)
        mode, kind, oid = meta.decode("ascii").split()
        path = raw.decode("utf-8")
        if source_path(path):
            if kind != "blob" or mode != "100644":
                raise RuntimeError(f"{path}: unexpected HEAD object/mode: {kind} {mode}")
            result[path] = (mode, oid)
    return result


def index_files():
    result = {}
    for record in records(git("ls-files", "--stage", "-z", "--", "src", "tests")):
        meta, raw = record.split(b"\t", 1)
        mode, oid, stage = meta.decode("ascii").split()
        path = raw.decode("utf-8")
        if source_path(path):
            if stage != "0":
                raise RuntimeError(f"{path}: unmerged index entry")
            result[path] = (mode, oid)
    return result


def main():
    head = head_files()
    index = index_files()
    if not head or index != head:
        raise RuntimeError("C/H HEAD and index differ; preserve staged changes.")
    payload = b"\0".join(path.encode("utf-8") for path in head) + b"\0"
    values = records(git("check-attr", "-z", "--stdin", *ATTRS, data=payload))
    if len(values) != len(head) * len(ATTRS) * 3:
        raise RuntimeError("Unexpected git check-attr output")
    errors = []
    for i in range(0, len(values), 3):
        path, key, value = [v.decode("utf-8") for v in values[i:i + 3]]
        if ATTRS.get(key) != value:
            errors.append(f"{path}: {key}={value}; expected {ATTRS.get(key)}")
    if errors:
        raise RuntimeError("\n".join(errors) + "\nInspect git info/attributes and global attributes.")
    for path, (_, oid) in head.items():
        original = git("cat-file", "blob", oid)
        original.decode("utf-8")
        if original.startswith(b"\xef\xbb\xbf") or b"\r" in original:
            errors.append(f"{path}: HEAD blob is not UTF-8 without BOM and LF")
        current = (ROOT / path).read_bytes()
        if current != original:
            kind = "CRLF only" if current.replace(b"\r\n", b"\n") == original else "content differs"
            errors.append(f"{path}: working bytes differ ({kind}); no files changed")
            continue
        filtered = git("hash-object", f"--path={path}", "--stdin", data=current).strip().decode("ascii")
        if filtered != oid:
            errors.append(f"{path}: Git clean hash differs despite matching raw bytes")
    status = git("status", "--porcelain=v1", "--untracked-files=no", "--", "src", "tests")
    if status:
        errors.append("Git reports tracked src/tests changes:\n" + status.decode("utf-8", errors="replace"))
    if errors:
        raise RuntimeError("\n".join(errors))
    print(f"PASS: {len(head)} C/H files; HEAD/index/raw bytes/clean hash/attributes match")


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, RuntimeError, subprocess.CalledProcessError) as exc:
        print(f"FAIL: {exc}", file=sys.stderr)
        raise SystemExit(1)
