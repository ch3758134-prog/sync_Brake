"""导入固定版本的原始 SDK；仅解包和校验，不执行厂商程序。"""
import argparse
import hashlib
from pathlib import Path, PurePosixPath
import stat
import tempfile
import zipfile

SDK_SHA256 = "07fc1595f0cbb63b6ed78b252d82aa6c337779eaffc478c2cebdf401f135a292"
SDK_FILES = 1229
ROOT = Path(__file__).resolve().parents[2]
DEST = ROOT / "vendor" / "ytmicro" / "sdk-1.5.0"


def sha256(data):
    return hashlib.sha256(data).hexdigest()


def import_sdk(archive):
    # 同一次读取用于摘要与解包，避免核验后替换输入文件。
    from io import BytesIO

    payload = archive.read_bytes()
    if sha256(payload) != SDK_SHA256:
        raise ValueError("SDK SHA-256 mismatch; use the original 1.5.0 archive")
    with zipfile.ZipFile(BytesIO(payload)) as source:
        if source.testzip() is not None:
            raise ValueError("SDK ZIP CRC failed")
        files = {}
        for entry in source.infolist():
            name = PurePosixPath(entry.filename)
            if (name.is_absolute() or ".." in name.parts or "\\" in entry.filename
                    or ":" in entry.filename or stat.S_ISLNK(entry.external_attr >> 16)):
                raise ValueError("Unsafe SDK archive entry: " + entry.filename)
            if not entry.is_dir():
                if name in files:
                    raise ValueError("Duplicate SDK entry: " + entry.filename)
                files[name] = source.read(entry)
        if len(files) != SDK_FILES:
            raise ValueError("Unexpected SDK file count")
        for directory in (DEST.parent.parent, DEST.parent, DEST):
            if directory.is_symlink():
                raise ValueError("SDK directory must not be a symbolic link")
        if DEST.exists():
            existing = {p.relative_to(DEST).as_posix() for p in DEST.rglob("*") if p.is_file()}
            if (existing != {p.as_posix() for p in files}
                    or any(p.is_symlink() for p in DEST.rglob("*"))
                    or any((DEST / p).read_bytes() != data for p, data in files.items())):
                raise ValueError("Existing SDK differs; back it up and remove it before import")
            print(f"SDK already verified: {len(files)} files")
            return
        DEST.parent.mkdir(parents=True, exist_ok=True)
        with tempfile.TemporaryDirectory(prefix="sdk-import-", dir=DEST.parent) as temp:
            staging = Path(temp) / "sdk"
            staging.mkdir()
            for name, data in files.items():
                path = staging / name
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_bytes(data)
            if any((staging / p).read_bytes() != data for p, data in files.items()):
                raise ValueError("SDK write verification failed")
            staging.rename(DEST)
        print(f"SDK imported and verified: {len(files)} files")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archive", type=Path, help="Original YTM32B1LE0_1_5_0.zip")
    args = parser.parse_args()
    try:
        import_sdk(args.archive)
    except (OSError, ValueError, zipfile.BadZipFile) as error:
        parser.exit(1, f"SDK import failed: {error}\n")
