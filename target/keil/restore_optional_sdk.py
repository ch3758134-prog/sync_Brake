"""按需恢复 Git 仓库内两份无损归档的官方 SDK 资源，不是 W0 编译前置步骤。"""
import hashlib
import lzma
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
FILES = [
    [
        "vendor/ytmicro/sdk-1.5.0/YTM32Bx_SDK/platform/devices/YTM32B1LE0/YTM32B1LE0.svd",
        "0e0fc52bb180b458a1247838a25d2578ecafd8f9da7f553069d778444b993536"
    ],
    [
        "vendor/ytmicro/sdk-1.5.0/YTM32Bx_SDK/CMSIS/DSP/Source/CommonTables/arm_common_tables.c",
        "058bf0ae2e73efb019e7c52c134b7f7fea16ac95646fd9210c6912b60e84c1d1"
    ]
]

for relative, expected in FILES:
    target = ROOT / relative
    data = lzma.decompress(target.with_name(target.name + ".xz").read_bytes())
    if hashlib.sha256(data).hexdigest() != expected:
        raise SystemExit(f"SDK archive hash mismatch: {relative}")
    if target.exists():
        if hashlib.sha256(target.read_bytes()).hexdigest() != expected:
            raise SystemExit(f"Existing file differs; not overwritten: {relative}")
    else:
        with target.open("xb") as output:
            output.write(data)
    print(f"Verified: {relative}")
