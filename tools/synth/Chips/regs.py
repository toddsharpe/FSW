#!/usr/bin/env python3
"""Lists a chip's registers by name from its SVD, for what Synth says about an address.

Usage: tools/synth/Chips/regs.py STM32H755_CM7.svd > tools/synth/Chips/stm32h755.regs

STM32CubeProgrammer has the SVDs, in its SVD folder. Each peripheral is a line of its name and address, then one of its registers' names, each with its offset. Only names and offsets are taken: many of the reset values ST gives there are not the reference manual's, so Synth's models state their own.
"""
import sys
import xml.etree.ElementTree as ET

peripherals = {i.findtext("name"): i for i in ET.parse(sys.argv[1]).getroot().find("peripherals")}
for name, peripheral in sorted(peripherals.items(), key=lambda i: int(i[1].findtext("baseAddress"), 0)):
	source = peripheral
	while source.find("registers") is None:
		source = peripherals[source.get("derivedFrom")]
	registers = {}
	for register in source.find("registers"):
		if register.tag != "register":
			continue
		label = register.findtext("name").removeprefix(name + "_").rstrip("_")
		label = label.removesuffix("_Output").removesuffix("_Input")
		offset = int(register.findtext("addressOffset"), 0)
		for i in range(int(register.findtext("dim") or 1)):
			registers.setdefault(offset + i * int(register.findtext("dimIncrement") or "0", 0), label.replace("%s", str(i)))
	print(f"{name} {int(peripheral.findtext('baseAddress'), 0):08x}")
	print(" ".join(f"{offset:x}:{label}" for offset, label in sorted(registers.items())))
