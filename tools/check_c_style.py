"""检查 BrakeSync 自研 C/H 及 C 测试的最低排版规则；不替代代码审查。"""
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[1]
FILES = sorted(p for name in ("src", "tests") for p in (ROOT / name).rglob("*")
               if p.is_file() and p.suffix in (".c", ".h"))
MAX_COLUMNS = 120


def check_file(path):
    errors = []
    relative = path.relative_to(ROOT)
    data = path.read_bytes()
    try:
        text = data.decode("utf-8")
    except UnicodeDecodeError:
        return [f"{relative}: not UTF-8"]
    if data.startswith(b"\xef\xbb\xbf") or b"\r" in data:
        errors.append(f"{relative}: use UTF-8 without BOM and LF line endings")
    if not text.endswith("\n") or text.endswith("\n\n"):
        errors.append(f"{relative}: expected one final newline")
    if not re.match(r"/\*\*[\s\S]*?@file\s+\S+[\s\S]*?@brief\s+\S+", text):
        errors.append(f"{relative}: missing file responsibility comment")

    # 去除注释和字面量，保留换行，避免把注释示例当作代码。
    code = re.sub(r'/\*[\s\S]*?\*/|//[^\n]*|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'',
                  lambda m: "\n" * m.group(0).count("\n"), text)
    for number, line in enumerate(text.splitlines(), 1):
        if "\t" in line or line.rstrip() != line:
            errors.append(f"{relative}:{number}: tab or trailing whitespace")
        if len(line) > MAX_COLUMNS:
            errors.append(f"{relative}:{number}: line exceeds {MAX_COLUMNS} characters")
    for number, line in enumerate(code.splitlines(), 1):
        stripped = line.strip()
        if re.search(r"\)\s*\{\s*(?!0\})", stripped) and not re.search(r"=\s*\([^)]*\)\{0\}", stripped):
            errors.append(f"{relative}:{number}: put block brace on its own line")
        if re.search(r"\belse\s*\{", stripped):
            errors.append(f"{relative}:{number}: put else brace on its own line")
        # 忽略 for 头部括号中的分号；其余一行最多一个语句结束符。
        depth = 0
        semicolons = 0
        for char in stripped:
            if char == "(":
                depth += 1
            elif char == ")":
                depth -= 1
            elif char == ";" and depth <= 0:
                semicolons += 1
        if semicolons > 1:
            errors.append(f"{relative}:{number}: multiple statements on one line")
    return errors


errors = [error for path in FILES for error in check_file(path)]
if not FILES:
    errors.append("No self-developed C/H files found")
if errors:
    print("\n".join(errors), file=sys.stderr)
    raise SystemExit(1)
print(f"PASS: {len(FILES)} C/H files; mechanical style checks only")
