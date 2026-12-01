#!/usr/bin/env python3
"""检查 Keil 所有引用路径、组名和厂商配置，不能替代 ArmClang 编译。"""
from pathlib import Path
from xml.etree import ElementTree as ET

root = Path(__file__).resolve().parents[1]
proj = root / "Project" / "BrakeSync.uvprojx"
x = ET.parse(proj)

assert x.findtext(".//TargetName") == "BrakeSync"
assert x.findtext(".//TargetCommonOption/Device") == "YTM32B1LE05"
assert x.findtext(".//TargetCommonOption/PackID") == "YTMicro.YTM32B1LE0_DFP.1.4.0"

files = []
for group in x.findall(".//Target/Groups/Group"):
    name = group.findtext("GroupName")
    for elem in group.findall("./Files/File/FilePath"):
        relative = (elem.text or "").replace("\\", "/")
        full = (proj.parent / relative).resolve()
        assert full.is_file(), f"缺失工程文件 {name}: {relative}"
        assert full.is_relative_to(root), f"引用逃逸工程目录: {relative}"
        files.append(full)
assert len(files) == len(set(files)), "Keil 工程文件重复引用"

include_elements = x.findall(".//TargetArmAds/Cads/VariousControls/IncludePath")
assert include_elements, "没有编译器头文件路径"
for item in include_elements:
    for path in (item.text or "").split(";"):
        assert (proj.parent / path.replace("\\", "/")).is_dir(), f"缺失 IncludePath: {path}"

sc = x.findtext(".//TargetArmAds/LDads/ScatterFile") or ""
assert (proj.parent / sc.replace("\\", "/")).is_file(), f"缺失 scatter: {sc}"
for name in ("App", "Driver", "Board", "Test", "Vendor Config",
             "Vendor Startup", "Vendor SDK"):
    assert x.find(f".//Target/Groups/Group[GroupName='{name}']") is not None, name

all_c = [p for p in root.rglob("*.c") if "Host" not in p.parts]
mapped_c = [p for p in files if p.suffix == ".c"]
assert set(all_c) == set(mapped_c), f"C 文件引用不完整: {set(all_c) - set(mapped_c)}"
assert (root / "Vendor/Config/Gpio_Interrupt_Demo.yct").is_file()
assert (root / "Vendor/SDK/licenses/BSD-3-Clause.txt").is_file()
assert (root / "Project/Objects").is_dir()
print(f"PASS: {len(files)} 个 Keil 文件引用，{len(mapped_c)} 个 C 源文件，头文件路径及 scatter 均存在")
print("Keil ArmClang Build: NOT RUN; Flash: NOT RUN; Board Test: NOT RUN")
