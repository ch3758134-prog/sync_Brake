"""Check PFlash image and critical LE05 linker symbols, not a bench test."""
import pathlib
import struct
import subprocess
import sys

FLASH_END = 0x20000
SRAM_START = 0x20000000
STACK_BOTTOM = 0x20003C00
STACK_TOP = 0x20004000


def require(condition, message):
    if not condition:
        raise ValueError(message)


def read_hex(path):
    memory = {}
    base = 0
    eof = False
    for line in path.read_text(encoding="ascii").splitlines():
        require(not eof and line.startswith(":"), "invalid HEX record order")
        record = bytes.fromhex(line[1:])
        require(len(record) >= 5 and len(record) == record[0] + 5, "invalid HEX length")
        require(sum(record) % 256 == 0, "invalid HEX checksum")
        count, high, low, kind = record[:4]
        address = (high << 8) | low
        data = record[4:-1]
        if kind == 0:
            require(base + address + count <= FLASH_END, "image writes outside PFlash")
            for index, value in enumerate(data):
                location = base + address + index
                require(location not in memory, "overlapping HEX data")
                memory[location] = value
        elif kind == 1:
            require(count == 0 and address == 0, "invalid EOF")
            eof = True
        elif kind in (2, 4):
            require(count == 2 and address == 0, "invalid extended address")
            base = int.from_bytes(data, "big") << (4 if kind == 2 else 16)
        elif kind in (3, 5):
            require(count == 4 and address == 0, "invalid start address record")
        else:
            raise ValueError(f"unsupported HEX record type {kind}")
    require(eof and memory, "missing HEX EOF or image")
    require(all(i in memory for i in range(0xC0)), "incomplete vector table")
    return memory


def verify(hex_path, elf_path, nm):
    memory = read_hex(hex_path)
    sp, reset = struct.unpack("<II", bytes(memory[i] for i in range(8)))
    require(sp == STACK_TOP, f"invalid initial MSP: {sp:#010x}")
    require((reset & 1) and 0xC0 <= (reset & ~1) < FLASH_END, "invalid Thumb reset vector")
    require((reset & ~1) in memory, "reset handler absent from image")
    symbols = {}
    for line in subprocess.check_output([nm, "-n", str(elf_path)], text=True).splitlines():
        parts = line.split()
        if len(parts) == 3:
            try:
                symbols[parts[2]] = int(parts[0], 16)
            except ValueError:
                pass
    require(symbols["__StackTop"] == STACK_TOP, "stack top mismatch")
    require(symbols["__StackLimit"] == STACK_BOTTOM, "stack limit mismatch")
    require(symbols["__VECTOR_RAM"] == SRAM_START, "RAM vector relocation mismatch")
    require(symbols["__RAM_VECTOR_TABLE_SIZE"] == 0xC0, "RAM vector size mismatch")
    require((symbols["Reset_Handler"] & ~1) == (reset & ~1), "reset symbol mismatch")
    require(SRAM_START + 0xC0 <= symbols["__DATA_RAM"] <= symbols["__HeapLimit"] <= STACK_BOTTOM,
            "invalid RAM data/heap layout")
    require(SRAM_START + 0xC0 <= symbols["__CODE_RAM"] <= symbols["__code_ram_end__"] <= STACK_BOTTOM,
            "invalid RAM code layout")
    require(max(memory) < symbols["__rom_end"] <= FLASH_END, "invalid ROM load image end")
    if "Flash_Program" in symbols:
        require("__code_ram_start__" in symbols and "FLASH_LaunchCommandSequence" in symbols,
                "missing RAM flash command routine")
        require(symbols["__code_ram_start__"] <= (symbols["FLASH_LaunchCommandSequence"] & ~1)
                < symbols["__code_ram_end__"], "flash command routine not in RAM")
    print(f"Image layout PASS: {len(memory)} programmed bytes, MSP={sp:#010x}, reset={reset:#010x}")
    print(f"RAM data/heap end={symbols['__HeapLimit']:#010x}; reserved stack=1024 bytes")


if __name__ == "__main__":
    if len(sys.argv) != 4:
        sys.exit("Usage: verify_image.py image.hex image.elf arm-none-eabi-nm")
    try:
        verify(pathlib.Path(sys.argv[1]), pathlib.Path(sys.argv[2]), sys.argv[3])
    except (OSError, ValueError, KeyError, subprocess.CalledProcessError) as error:
        sys.exit(f"Image layout FAIL: {error}")
