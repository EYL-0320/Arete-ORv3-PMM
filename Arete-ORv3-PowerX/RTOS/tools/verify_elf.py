#!/usr/bin/env python3
"""Verify Cortex-M33 vector ownership and static RTOS allocation in a linked ELF."""
import argparse
import pathlib
import struct
import subprocess
import tempfile

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("elf", type=pathlib.Path)
parser.add_argument("--mode", choices=("rtos", "bare"), default="rtos")
parser.add_argument("--prefix", default="arm-none-eabi-")
args = parser.parse_args()
if not args.elf.is_file():
    raise SystemExit(f"ELF not found: {args.elf}")

def run(tool, *argv):
    return subprocess.check_output([args.prefix + tool, *map(str, argv)], text=True)

def check(condition, name):
    if not condition:
        raise SystemExit(f"[FAIL] {name}")
    print(f"[PASS] {name}")

symbols = {}
for line in run("nm", "-S", "--defined-only", args.elf).splitlines():
    fields = line.split()
    if len(fields) == 4:
        address, size, kind, name = fields
        symbols[name] = (int(address, 16), int(size, 16), kind)
    elif len(fields) == 3:
        address, kind, name = fields
        symbols[name] = (int(address, 16), 0, kind)

with tempfile.TemporaryDirectory() as td:
    table = pathlib.Path(td) / "vectors.bin"
    run("objcopy", "--dump-section", f".isr_vector={table}", args.elf, pathlib.Path(td) / "copy.elf")
    raw = table.read_bytes()

for index, name in [(11, "SVC_Handler"), (14, "PendSV_Handler"),
                    (15, "SysTick_Handler"), (16 + 49, "TIM6_IRQHandler")]:
    address, _, kind = symbols[name]
    vector = struct.unpack_from("<I", raw, index * 4)[0]
    check(vector == (address | 1), f"{name} vector = 0x{vector:08x}")
    if args.mode == "rtos":
        check(kind == "T", f"{name} strong implementation")
    elif name == "TIM6_IRQHandler":
        check(kind in ("W", "w"), "TIM6 not used in bare-metal mode")

if args.mode == "rtos":
    for name in ("HAL_InitTick", "PMM_RTOS_Start", "vTaskStartScheduler",
                 "xTaskCreateStatic", "vApplicationStackOverflowHook"):
        check(symbols.get(name, (0, 0, ""))[2] == "T", f"{name} linked")
    for name, expected_size in [("app_stack", 4096), ("idle_stack", 1024)]:
        matches = [value for symbol, value in symbols.items()
                   if symbol == name or symbol.startswith(name + ".")]
        check(len(matches) == 1 and matches[0][1] == expected_size
              and matches[0][0] % 8 == 0, f"{name}: {expected_size} bytes, 8-byte aligned")
    for forbidden in ("pvPortMalloc", "vPortFree"):
        check(forbidden not in symbols, f"No {forbidden} linked")
else:
    for name in ("PMM_RTOS_Start", "vTaskStartScheduler", "xTaskCreateStatic"):
        check(name not in symbols, f"No {name} linked in bare mode")
    check(symbols["HAL_InitTick"][2] in ("W", "w"), "Original HAL timebase")

print("RESULT=PASS (link-time inspection; no hardware execution)")
