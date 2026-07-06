#!/usr/bin/env python3
"""
Merges ARM Cortex-M4 core peripherals (NVIC, SysTick, MPU, etc.) from the
official STM32CubeCLT Core/Cortex-M4.svd into STM32F407.svd.

Output: STM32F407_with_core.svd (same directory as this script)
"""

import os
import xml.etree.ElementTree as ET

VENDOR_SVD = "/opt/ST/STM32CubeCLT_1.21.0/STMicroelectronics_CMSIS_SVD/STM32F407.svd"
CORE_SVD   = "/opt/ST/STM32CubeCLT_1.21.0/STMicroelectronics_CMSIS_SVD/Core/Cortex-M4.svd"
DST        = os.path.join(os.path.dirname(os.path.abspath(__file__)), "STM32F407_with_core.svd")

# Preserve original formatting by working at text level
ET.register_namespace("", "")

def extract_core_peripheral_xml(core_svd_path):
    """Return list of (name, raw_xml_string) for each peripheral in the core SVD."""
    tree = ET.parse(core_svd_path)
    root = tree.getroot()
    peripherals_elem = root.find(".//peripherals")
    results = []
    if peripherals_elem is None:
        return results
    for p in peripherals_elem:
        name_elem = p.find("name")
        if name_elem is not None:
            raw = ET.tostring(p, encoding="unicode")
            # Indent each line by 2 spaces to match vendor SVD style
            indented = "\n".join("  " + line for line in raw.splitlines())
            results.append((name_elem.text, indented))
    return results

def main():
    with open(VENDOR_SVD, "r", encoding="utf-8") as f:
        vendor_content = f.read()

    core_peripherals = extract_core_peripheral_xml(CORE_SVD)

    insert_block = "\n"
    for name, xml_str in core_peripherals:
        insert_block += f"  <!-- ARM Cortex-M4 core: {name} -->\n"
        insert_block += xml_str + "\n"

    merged = vendor_content.replace(
        "  </peripherals>",
        insert_block + "  </peripherals>",
        1
    )

    with open(DST, "w", encoding="utf-8") as f:
        f.write(merged)

    names = [n for n, _ in core_peripherals]
    print(f"Inserted core peripherals: {', '.join(names)}")
    print(f"Done → {DST}")

if __name__ == "__main__":
    main()
