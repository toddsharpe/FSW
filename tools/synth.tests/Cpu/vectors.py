#!/usr/bin/env python3
"""Writes vectors.bin: instructions with random operands, and what Unicorn, which is QEMU's processor, makes of each. InstructionTest holds Synth to them.

Usage: python3 tools/synth.tests/Cpu/vectors.py tools/synth.tests/Cpu/vectors.bin [seed] [cases of each instruction]

It takes pip's unicorn 2.1.4, whose Cortex-M7 runs the integer and the single precision instructions. That one has no double precision, so those and FPv5's run on its ARMv8 processor in Thumb state, which gives the same answers.

A case is little endian: the bytes of code, how many instructions they are, flags (1: only the M7 has it, 2: it has S registers), and how many things it changed; the code; R0 to R12 and R14; the flags N Z C V Q and GE as MSR takes them; S0 to S31 when it has them; the seed of the memory at RAM and its CRC after; and each change, a number and its value: 0 to 13 for the registers in that order, 14 the flags, 15 FPSCR, 16 to 47 S0 to S31, and 48 the PC.

Left out are what the architecture leaves unpredictable, and SMLAD's Q flag, which this QEMU sets when only the two products overflow.
"""

import random
import struct
import sys
import zlib

from unicorn import UC_ARCH_ARM, UC_MODE_MCLASS, UC_MODE_THUMB, Uc, UcError
from unicorn import arm_const as A

FLASH, CODE, RAM, SIZE = 0x08000000, 0x08010000, 0x20008000, 0x400
REGS = [getattr(A, f"UC_ARM_REG_R{i}") for i in range(13)] + [A.UC_ARM_REG_LR]
FS = [getattr(A, f"UC_ARM_REG_S{i}") for i in range(32)]
rnd = random.Random(int(sys.argv[2]) if len(sys.argv) > 2 else 1)


def fill(seed, size):
    x = seed
    w = []
    for _ in range(size // 4):
        x = (x * 1664525 + 1013904223) & 0xFFFFFFFF
        w.append(x)
    return struct.pack(f"<{size//4}I", *w)


def machine(model, m):
    uc = Uc(UC_ARCH_ARM, UC_MODE_THUMB | (UC_MODE_MCLASS if m else 0))
    uc.ctl_set_cpu_model(model)
    uc.mem_map(FLASH, 0x80000)
    uc.mem_map(0x20000000, 0x20000)
    uc.mem_write(CODE + 0x40, fill(12345, 0x2000))
    if not m:
        uc.mem_write(FLASH, struct.pack("<HH", 0xEE11, 0x0F50) + struct.pack("<HH", 0xF440, 0x0070) + struct.pack("<HH", 0xEE01, 0x0F50))
        uc.emu_start(FLASH | 1, FLASH + 12)
        uc.reg_write(A.UC_ARM_REG_FPEXC, 0x40000000)
    return uc


M = machine(A.UC_CPU_ARM_CORTEX_M7, True)
V = machine(A.UC_CPU_ARM_MAX, False)

LOW = list(range(8))
ANY = list(range(13)) + [14]


def bits(t, f):
    """'0100 dddd' with each letter's field from f, by its lowest bit last."""
    t = t.replace(" ", "")
    assert len(t) in (16, 32), t
    left = {k: t.count(k) for k in f}
    v = 0
    for c in t:
        v <<= 1
        if c in "01":
            v |= int(c)
        else:
            left[c] -= 1
            v |= f[c] >> left[c] & 1
    return v


def enc(v, n):
    return struct.pack("<H", v) if n == 16 else struct.pack("<HH", v >> 16, v & 0xFFFF)


# (template, kinds of each field, options): L a low register, R any but SP and PC, i a random number, and memory forms by hand.
T = []


def t(s, **k):
    T.append((s, k))


for s in (
    "0000 0iii iimm mddd",
    "0000 1iii iimm mddd",
    "0001 0iii iimm mddd",
    "0001 100m mmnn nddd",
    "0001 101m mmnn nddd",
    "0001 110i iinn nddd",
    "0001 111i iinn nddd",
    "0010 0ddd iiii iiii",
    "0010 1ddd iiii iiii",
    "0011 0ddd iiii iiii",
    "0011 1ddd iiii iiii",
    "1010 1ddd iiii iiii",
    "1011 0010 00mm mddd",
    "1011 0010 01mm mddd",
    "1011 0010 10mm mddd",
    "1011 0010 11mm mddd",
    "1011 1010 00mm mddd",
    "1011 1010 01mm mddd",
    "1011 1010 11mm mddd",
):
    t(s, low=1)
for op in range(16):
    t(f"0100 00{op:04b}mm mddd", low=1)
for op in (0, 1, 2):
    t(f"0100 01{op:02b} hmmm mddd", high=1)
# shifted register and immediate data processing
for op in (0, 1, 2, 3, 4, 8, 10, 11, 13, 14):
    for s in (0, 1):
        t(f"1110 101{op:04b}{s} nnnn 0iii dddd iiyy mmmm")
        t(f"1111 0i0{op:04b}{s} nnnn 0jjj dddd iiii iiii")
        if op in (2, 3):
            t(f"1110 101{op:04b}{s} 1111 0iii dddd iiyy mmmm")
            t(f"1111 0i0{op:04b}{s} 1111 0jjj dddd iiii iiii")
for op in (0, 4, 8, 13):
    t(f"1110 101{op:04b}1 nnnn 0iii 1111 iiyy mmmm")
    t(f"1111 0i0{op:04b}1 nnnn 0jjj 1111 iiii iiii")
t("1110 1010 1100 nnnn 0iii dddd iiy0 mmmm")
for s in ("1111 0i10 0000 nnnn 0jjj dddd iiii iiii", "1111 0i10 1010 nnnn 0jjj dddd iiii iiii", "1111 0i10 0100 kkkk 0jjj dddd iiii iiii", "1111 0i10 1100 kkkk 0jjj dddd iiii iiii"):
    t(s)
t("1111 0011 00y0 nnnn 0iii dddd ii0j jjjj", sat=1)
t("1111 0011 10y0 nnnn 0iii dddd ii0j jjjj", sat=1)
t("1111 0011 0010 nnnn 0000 dddd 0000 jjjj")
t("1111 0011 1010 nnnn 0000 dddd 0000 jjjj")
t("1111 0011 0100 nnnn 0iii dddd ii0j jjjj", field=1)
t("1111 0011 1100 nnnn 0iii dddd ii0j jjjj", field=1)
t("1111 0011 0110 nnnn 0iii dddd ii0j jjjj", insert=1)
t("1111 0011 0110 1111 0iii dddd ii0j jjjj", insert=1)
for ty in range(4):
    for s in (0, 1):
        t(f"1111 1010 0{ty:02b}{s} nnnn 1111 dddd 0000 mmmm", amount=1)
for op in range(6):
    t(f"1111 1010 0{op:03b} nnnn 1111 dddd 10ii mmmm")
    t(f"1111 1010 0{op:03b} 1111 1111 dddd 10ii mmmm")
for op in (0, 1, 2, 4, 5, 6):
    for k in (0, 1, 2, 4, 5, 6):
        t(f"1111 1010 1{op:03b} nnnn 1111 dddd 0{k:03b} mmmm", halves=1)
for k in range(4):
    t(f"1111 1010 1000 nnnn 1111 dddd 10{k:02b} mmmm", halves=1)
    t(f"1111 1010 1001 mmmm 1111 dddd 10{k:02b} mmmm")
t("1111 1010 1010 nnnn 1111 dddd 1000 mmmm")
t("1111 1010 1011 mmmm 1111 dddd 1000 mmmm")
t("1111 1011 0000 nnnn 1111 dddd 0000 mmmm")
t("1111 1011 0000 nnnn aaaa dddd 0000 mmmm")
t("1111 1011 0000 nnnn aaaa dddd 0001 mmmm")
for a in ("aaaa", "1111"):
    for k in range(4):
        t(f"1111 1011 0001 nnnn {a} dddd 00{k:02b} mmmm", halves=1)
    for op in (2, 3, 4, 5, 6):
        if op == 6 and a == "1111":
            continue
        for k in (0, 1):
            t(f"1111 1011 0{op:03b} nnnn {a} dddd 000{k} mmmm", halves=1)
    t(f"1111 1011 0111 nnnn {a} dddd 0000 mmmm")
for op in (0, 2, 4, 6):
    t(f"1111 1011 1{op:03b} nnnn llll dddd 0000 mmmm", long=1)
t("1111 1011 1001 nnnn 1111 dddd 1111 mmmm")
t("1111 1011 1011 nnnn 1111 dddd 1111 mmmm")
for k in range(4):
    t(f"1111 1011 1100 nnnn llll dddd 10{k:02b} mmmm", long=1)
for k in (0, 1):
    t(f"1111 1011 1100 nnnn llll dddd 110{k} mmmm", long=1)
    t(f"1111 1011 1101 nnnn llll dddd 110{k} mmmm", long=1)
t("1111 1011 1110 nnnn llll dddd 0110 mmmm", long=1)
t("1111 0011 1000 nnnn 1000 1100 0000 0000")
t("1111 0011 1110 1111 1000 dddd 0000 0000")
# loads and stores: rn the base, x the offset register
for b in range(8):
    t(f"0101 {b:03b}x xxnn nddd", mem=1, low=1)
for b in ("0110 0", "0110 1", "0111 0", "0111 1", "1000 0", "1000 1"):
    t(b + "iii iinn nddd", mem=1, low=1, clip=1)
for u in (0, 1):
    for sz in (0, 1, 2):
        for l in ((0, 0), (0, 1), (1, 1)):
            if sz == 2 and l == (1, 1):
                continue
            if u:
                t(f"1111 100{l[0]} 1{sz:02b}{l[1]} nnnn dddd 0000 iiii iiii", mem=1)
            else:
                t(f"1111 100{l[0]} 0{sz:02b}{l[1]} nnnn dddd 1u01 iiii iiii".replace("u01", "p01") if 0 else f"1111 100{l[0]} 0{sz:02b}{l[1]} nnnn dddd 1100 iiii iiii", mem=1)
                for puw in ("101", "111", "001", "011"):
                    t(f"1111 100{l[0]} 0{sz:02b}{l[1]} nnnn dddd 1{puw} iiii iiii", mem=1, wb=1)
                t(f"1111 100{l[0]} 0{sz:02b}{l[1]} nnnn dddd 0000 00ii xxxx", mem=1)
for p, w in ((1, 0), (1, 1), (0, 1)):
    for u in (0, 1):
        for l in (0, 1):
            t(f"1110 100{p} {u}1{w}{l} nnnn dddd eeee 00ii iiii", mem=1, wb=w, pair=1)
for l in (0, 1):
    t(f"1100 {l}nnn iiii iiii", mem=1, low=1, many=1)
for a in ("01", "10"):
    for w in (0, 1):
        for l in (0, 1):
            t(f"1110 100{a[0]} {a[1]}0{w}{l} nnnn 0i0i iiii iiii iiii", mem=1, many=1, wb=w)
t("1110 1000 1101 nnnn 1111 0000 0000 xxxx", mem=1, table=1)
t("1110 1000 1101 nnnn 1111 0000 0001 xxxx", mem=1, table=1)
t("1110 1000 0101 nnnn dddd 1111 iiii iiii", mem=1)
t("1110 1000 1101 nnnn dddd 1111 0100 1111", mem=1)
t("1110 1000 1101 nnnn dddd 1111 0101 1111", mem=1)
t("0100 1ddd iiii iiii", literal=1, low=1)
t("1111 1000 1101 1111 dddd iiii iiii iiii", literal=1)
# branches
t("1101 cccc iiii iiii", cond=1)
t("1110 0iii iiii iiii")
t("1011 00i1 iiii innn", low=1)
t("1011 10i1 iiii innn", low=1)
t("1111 0scc ccii iiii 10j0 jiii iiii iiii", cond=1, near=1)
t("1111 0sii iiii iiii 10j1 jiii iiii iiii", near=1)
t("1111 0sii iiii iiii 11j1 jiii iiii iiii", near=1)
t("0100 0111 0mmm m000", jump=1)
t("0100 0111 1mmm m000", jump=1)
# VFP: capital letters are vector registers, split as the encoding does
FP = []


def f(s, **k):
    FP.append((s, k))


for sz in (0, 1):
    for o in ("0D00", "0D01", "0D10", "0D11", "1D01", "1D10"):
        for x in (0, 1):
            f(f"1110 1110 {o} NNNN EEEE 101{sz} n{x}m0 MMMM", dp=sz)
    f(f"1110 1110 1D00 NNNN EEEE 101{sz} n0m0 MMMM", dp=sz)
    f(f"1110 1110 1D11 iiii EEEE 101{sz} 0000 iiii", dp=sz)
    for o in ("0000 01", "0000 11", "0001 01", "0001 11", "0100 01", "0100 11"):
        f(f"1110 1110 1D11 {o[:4]} EEEE 101{sz} {o[5:]}m0 MMMM", dp=sz)
    for x in ("01", "11"):
        f(f"1110 1110 1D11 0101 EEEE 101{sz} {x}00 0000", dp=sz)
    for x in ("01", "11"):
        f(f"1110 1110 1D11 1000 EEEE 101{sz} {x}m0 MMMM", dp=sz, fromint=1)
    for o in ("1100", "1101"):
        for x in ("01", "11"):
            f(f"1110 1110 1D11 {o} EEEE 101{sz} {x}m0 MMMM", dp=sz, toint=1)
    for o in ("1010", "1011", "1110", "1111"):
        for sx in (0, 1):
            f(f"1110 1110 1D11 {o} EEEE 101{sz} {sx}1i0 iiii", dp=sz, fixed=16 + 16 * sx)
    f(f"1110 1110 1D11 0111 EEEE 101{sz} 11m0 MMMM", dp=sz, width=1)
    for o in ("0010", "0011"):
        for x in ("01", "11"):
            f(f"1110 1110 1D11 {o} EEEE 101{sz} {x}m0 MMMM", dp=sz, half=1 + (o == "0011"), v8=sz)
    for x in ("01", "11"):
        f(f"1110 1110 1D11 0110 EEEE 101{sz} {x}m0 MMMM", dp=sz, v8=1)
    f(f"1110 1110 1D11 0111 EEEE 101{sz} 01m0 MMMM", dp=sz, v8=1)
    for cc in range(4):
        f(f"1111 1110 0D{cc:02b} NNNN EEEE 101{sz} n0m0 MMMM", dp=sz, v8=1)
    for x in (0, 1):
        f(f"1111 1110 1D00 NNNN EEEE 101{sz} n{x}m0 MMMM", dp=sz, v8=1)
    for r in range(4):
        f(f"1111 1110 1D11 10{r:02b} EEEE 101{sz} 01m0 MMMM", dp=sz, v8=1)
        for x in ("01", "11"):
            f(f"1111 1110 1D11 11{r:02b} EEEE 101{sz} {x}m0 MMMM", dp=sz, v8=1, toint=1)
f("1110 1110 0000 NNNN tttt 1010 n001 0000")
f("1110 1110 0001 NNNN tttt 1010 n001 0000")
f("1110 1100 01D0 uuuu tttt 1010 00m1 MMMM".replace("D", "0"), two=1)
f("1110 1100 0101 uuuu tttt 1010 00m1 MMMM", two=1)
f("1110 1100 0100 uuuu tttt 1011 0001 0MMM")
f("1110 1100 0101 uuuu tttt 1011 0001 0MMM")
f("1110 1110 1111 0001 tttt 1010 0001 0000")
f("1110 1110 1111 0001 1111 1010 0001 0000", cmpfirst=1)
for sz in (0, 1):
    for l in (0, 1):
        for u in (0, 1):
            f(f"1110 1101 {u}D0{l} bbbb EEEE 101{sz} 00ii iiii", mem=1, dpreg=sz)
        for o in ("1100 1D0", "1100 1D1", "1101 0D1"):
            f(f"1110 {o}{l} bbbb EEEE 101{sz} 000i iiii", mem=1, dpreg=sz, many=1)

SPEC32 = [
    0,
    0x80000000,
    0x7F800000,
    0xFF800000,
    0x7FC00000,
    0xFFC12345,
    0x7F812345,
    0xFFA00000,
    1,
    0x80000001,
    0x007FFFFF,
    0x00800000,
    0x7F7FFFFF,
    0xFF7FFFFF,
    0x3F800000,
    0xBF800000,
    0x3F000000,
    0x4F000000,
    0x4F800000,
    0xCF000000,
    0x3FC00000,
    0x40200000,
    0x33800000,
]
SPEC64 = [
    0,
    1 << 63,
    0x7FF0 << 48,
    0xFFF0 << 48,
    0x7FF8 << 48,
    0xFFF8000012345678,
    0x7FF0000012345678,
    1,
    (1 << 63) | 1,
    0x000FFFFFFFFFFFFF,
    0x7FEFFFFFFFFFFFFF,
    0x3FF0 << 48,
    0xBFF0 << 48,
    0x3FE0 << 48,
    0x41E0 << 48,
    0x41F0 << 48,
    0xC1E0 << 48,
    0x3FF8 << 48,
    0x4004 << 48,
    0x47F0 << 48,
    0x47EFFFFFF0000000,
    0x36A0 << 48,
    0x40EF << 48,
    0x3E70 << 48,
]


def f32():
    k = rnd.randrange(5)
    if k == 0:
        return rnd.choice(SPEC32)
    if k == 1:
        return rnd.getrandbits(32)
    if k == 2:
        return struct.unpack("<I", struct.pack("<f", rnd.randint(-70000, 70000) / rnd.choice([1, 2, 4, 3, 65536])))[0]
    return struct.unpack("<I", struct.pack("<f", rnd.uniform(-1, 1) * 2.0 ** rnd.randint(-40, 40)))[0]


def f64():
    k = rnd.randrange(5)
    if k == 0:
        return rnd.choice(SPEC64)
    if k == 1:
        return rnd.getrandbits(64)
    if k == 2:
        return struct.unpack("<Q", struct.pack("<d", rnd.randint(-5000000000, 5000000000) / rnd.choice([1, 2, 4, 3, 65536])))[0]
    return struct.unpack("<Q", struct.pack("<d", rnd.uniform(-1, 1) * 2.0 ** rnd.randint(-160, 160)))[0]


def word():
    k = rnd.randrange(6)
    return rnd.choice([0, 1, 2, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFF, 0xFFFF8000, 0x7FFF7FFF, 0x80008000, 0x8000, 0x7FFF, 0xFFFF0000]) if k == 0 else rnd.randrange(64) if k == 1 else rnd.getrandbits(32)


def case(tpl, fp):
    s, o = tpl
    n = len(s.replace(" ", ""))
    regs = [word() for _ in range(15)]
    regs[13] = 0x20010000
    if fp and o.get("dp") or o.get("dpreg"):
        fs = [w for _ in range(16) for w in struct.unpack("<II", struct.pack("<Q", f64()))]
    else:
        fs = [f32() for _ in range(32)]
    pick = LOW if o.get("low") else ANY
    f = {}
    base = rnd.choice(pick)
    others = [r for r in pick if r != base]
    f["n"] = base
    f["d"] = rnd.choice(others if o.get("mem") else pick)
    f["x"] = rnd.choice(others)
    f["m"] = rnd.choice(pick)
    f["a"] = rnd.choice(pick)
    f["l"] = rnd.choice([r for r in ANY if r != f["d"]])
    f["e"] = rnd.choice([r for r in others if r != f["d"]])
    for c in "ijkysuh":
        f[c] = rnd.getrandbits(16)
    f["c"] = rnd.randrange(14)
    if o.get("high"):
        d = rnd.choice(ANY)
        f["d"] = d & 7
        f["h"] = d >> 3
        f["m"] = rnd.choice(ANY)
        if s.startswith("0100 0101") and d < 8 and f["m"] < 8:
            f["m"] = rnd.choice([8, 9, 10, 11, 12, 14])
    if o.get("amount"):
        if f["m"] != f["n"]:
            regs[f["m"]] = rnd.choice([rnd.randrange(40), rnd.randrange(256), rnd.getrandbits(32)])
    if s.startswith("0100 00") and int(s.replace(" ", "")[6:10], 2) in (2, 3, 4, 7) and f["m"] != f["d"]:
        regs[f["m"]] = rnd.choice([rnd.randrange(40), rnd.randrange(256)])
    if o.get("field"):
        lsb = rnd.randrange(32)
        f["i"] = lsb
        f["j"] = rnd.randrange(32 - lsb)
    if o.get("insert"):
        lsb = rnd.randrange(32)
        f["i"] = lsb
        f["j"] = rnd.randrange(lsb, 32)
    if o.get("sat") and f["y"] & 1 and f["i"] & 31 == 0:
        f["i"] |= 1
    if o.get("halves") and rnd.random() < 0.3:
        for r in (f["n"], f["m"]):
            regs[r] = rnd.choice([0x7FFF8000, 0x80007FFF, 0x7F80FF01, 0x80808080, 0x7F7F7F7F, 0xFFFFFFFF, 0x80008000])
    if "j" in s and " 0i0" in s[:9] or "jjj" in s:
        pass
    if o.get("mem"):
        regs[base] = RAM + 0x200 + 4 * rnd.randrange(-20, 20)
        if o.get("table"):
            regs[f["x"]] = rnd.randrange(32)
        elif "x" in s:
            regs[f["x"]] = rnd.randrange(16) * rnd.choice([1, 2, 4])
        if o.get("many"):
            if n == 16:
                f["i"] = (f["i"] & 0xFF) or 1
            else:
                m = f["i"] & 0x5FFF
                if o.get("wb"):
                    m &= ~(1 << base)
                m &= 0xFFFF
                while bin(m).count("1") < 2:
                    m |= 1 << rnd.choice([r for r in others if r != 13])
                f["i"] = m
            if n == 16 and "l" not in o and s.startswith("1100 0") and f["i"] >> base & 1 and f["i"] & ((1 << base) - 1):
                f["i"] &= ~(1 << base)
                f["i"] = f["i"] or 1 << rnd.choice(others)
        if not o.get("many") and not o.get("pair"):
            if rnd.random() < 0.5:
                f["i"] &= ~3
    if o.get("jump"):
        f["m"] = rnd.choice(ANY)
        regs[f["m"]] = FLASH + 0x4000 + 2 * rnd.randrange(100) | 1
    if o.get("near"):
        s2 = s
        # keep the target inside the mapped flash
        sign = rnd.getrandbits(1)
        f["s"] = sign
        f["j"] = 3 if "cc" not in s else (3 if sign else 0)
        if "cc" in s:
            f["j"] = 3 if sign else 0
        body = s.replace(" ", "").count("i")
        f["i"] = rnd.randrange(0x1000) if not sign else (1 << body) - 1 - rnd.randrange(0x1000)
    pairs = None
    if fp:
        dp = o.get("dp", 0) or o.get("dpreg", 0)

        def reg():
            return rnd.randrange(16) if dp else rnd.randrange(32)

        d, nn, m = reg(), reg(), reg()
        wd = ws = dp
        if o.get("toint") or (o.get("half") == 2):
            wd = 0
        if o.get("fromint") or o.get("half") == 1:
            ws = 0
        if o.get("width"):
            wd, ws = 1 - dp, dp
        d = rnd.randrange(16) if wd else rnd.randrange(32)
        m = rnd.randrange(16) if ws else rnd.randrange(32)
        if o.get("half") == 1:
            fs[m if not dp else m] = rnd.choice([rnd.getrandbits(32), 0x7C00FC00, 0x7E017C01, 0x03FF0001, 0x3C00C000])
        if o.get("two"):
            m = rnd.randrange(31)
        if o.get("many"):
            cnt = rnd.randrange(1, 8 if dp else 16)
            d = rnd.randrange(0, (16 if dp else 32) - cnt + 1)
            f["i"] = cnt * 2 if dp else cnt
        if o.get("fixed"):
            f["i"] = o["fixed"] - rnd.randrange(0 if 1 else 1, o["fixed"] + 1)
            f["i"] = ((f["i"] & 1) << 4) | (f["i"] >> 1)

        def split(v, wide, hi, lo):
            if wide:
                f[hi], f[lo] = v & 15, v >> 4
            else:
                f[hi], f[lo] = v >> 1, v & 1

        split(d, wd, "E", "D")
        split(nn, dp, "N", "n")
        split(m, ws, "M", "m")
        if "0MMM" in s:
            f["M"] = rnd.randrange(8)
        f["t"] = rnd.choice(ANY)
        f["u"] = rnd.choice([r for r in ANY if r != f["t"]])
        f["b"] = rnd.choice(ANY)
        if o.get("mem"):
            regs[f["b"]] = RAM + 0x200 + 4 * rnd.randrange(-20, 20)
        need = [c for c in "DNEMn m".replace(" ", "") if c in s]
    if o.get("fixed"):
        # the encoding has imm4:i, the low bit apart
        v = f["i"]
        b = s.replace(" ", "")
        out = ""
        seq = [v >> 4 & 1, v >> 3 & 1, v >> 2 & 1, v >> 1 & 1, v & 1]
        k = 0
        for c in b:
            if c == "i":
                out += str(seq[k])
                k += 1
            else:
                out += c
        s = out
    code = enc(bits(s, {k: v for k, v in f.items() if k in s}), n)
    count = 1
    if o.get("cmpfirst"):
        code = struct.pack("<HH", 0xEEB4, 0x0A60) + code
        count = 2
    literal = o.get("literal")
    itable = (
        not fp
        and not o.get("near")
        and not o.get("jump")
        and not s.startswith(("1101", "1110 0", "1011 00i1", "1011 10i1"))
        and rnd.random() < 0.12
        and not o.get("table")
        or (fp and rnd.random() < 0.05 and count == 1 and not s.startswith("1111"))
    )
    if itable:
        c = rnd.randrange(14)
        code = struct.pack("<H", 0xBF00 | c << 4 | 8) + code
        count = 2
    return code, count, regs, fs, (1 if o.get("v8") or o.get("dp") or o.get("width") else 0)


def run(uc, code, count, regs, fs, psr, seed, v8):
    uc.mem_write(CODE, code + b"\x00\xbf" * 8)
    uc.ctl_remove_cache(CODE, CODE + 0x40)
    # a preamble gives the flags and GE, which only MSR sets
    uc.mem_write(FLASH + 0x8000, struct.pack("<HH", 0xF380, 0x8C00) if uc is M else struct.pack("<HH", 0xF38C if 0 else 0xF380, 0x8C00))
    uc.reg_write(A.UC_ARM_REG_R0, psr)
    uc.emu_start(FLASH + 0x8001, FLASH + 0x8004, count=1)
    for r, v in zip(REGS, regs[:13] + [regs[14]]):
        uc.reg_write(r, v)
    uc.reg_write(A.UC_ARM_REG_SP, regs[13])
    for r, v in zip(FS, fs):
        uc.reg_write(r, v)
    uc.reg_write(A.UC_ARM_REG_FPSCR, 0)
    mem = fill(seed, SIZE)
    uc.mem_write(RAM, mem)
    fault = 0
    pc = 0
    try:
        uc.emu_start(CODE | 1, FLASH + 0x7F000, count=count)
    except UcError as e:
        fault = 1
    pc = uc.reg_read(A.UC_ARM_REG_PC)
    status = uc.reg_read(A.UC_ARM_REG_XPSR if uc is M else A.UC_ARM_REG_CPSR)
    return fault, pc, [uc.reg_read(r) for r in REGS], status & 0xF80F0000, uc.reg_read(A.UC_ARM_REG_FPSCR) & 0xF0000007, [uc.reg_read(r) for r in FS], zlib.crc32(uc.mem_read(RAM, SIZE))


with open(sys.argv[1], "wb") as out:
    each = int(sys.argv[3]) if len(sys.argv) > 3 else 4
    total = 0
    for group, fp in ((T, False), (FP, True)):
        for template in group:
            done = 0
            while done < each:
                code, count, regs, fs, v8 = case(template, fp)
                psr = rnd.getrandbits(5) << 27 | rnd.getrandbits(4) << 16
                seed = rnd.getrandbits(32)
                fault, pc, r2, p2, f2, s2, crc = run(V if v8 else M, code, count, regs, fs, psr, seed, v8)
                if fault or (template[0].startswith("1111 1011 0010") and (p2 ^ psr) >> 27 & 1):
                    continue
                before = regs[:13] + [regs[14], psr, 0] + fs
                changes = [(i, now) for i, (was, now) in enumerate(zip(before, r2 + [p2, f2] + s2)) if was != now and (fp or i < 16)]
                if count == 1:
                    changes.append((48, pc))
                out.write(struct.pack("<BBBB", len(code), count, v8 | fp << 1, len(changes)) + code)
                out.write(struct.pack("<15I", *before[:15]) + (struct.pack("<32I", *fs) if fp else b"") + struct.pack("<II", seed, crc))
                for i, value in changes:
                    out.write(struct.pack("<BI", i, value))
                done += 1
                total += 1
print(total, "cases")
