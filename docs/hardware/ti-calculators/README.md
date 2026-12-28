# Texas Instruments calculator target profiles

Do not assume all TI calculators share a CPU, language, OS, executable format or memory map. Identify exact model and firmware before generating or running code.

| Target family | Processor/language routing |
|---|---|
| TI-83 Plus, classical TI-84 Plus | [Classic Z80](../../architectures/z80/README.md); model-specific banked ROM/RAM, program formats and OS interfaces; [TI-Basic](../../languages/ti-basic/README.md) separately |
| TI-84 Plus CE family | eZ80-class target, with model/OS-specific native capabilities and TI-Basic. Do not assume Z80 binary or address-mode compatibility. |
| Other TI families | Research the exact calculator; no blanket 8-bit or Z80 assumption. |

Before writing native tutorials, record platform documentation, supported toolchain, OS services, memory pages, display dimensions, input and supported program file formats. Device I/O and OS calls must come from the correct model reference. Do not bypass firmware restrictions or testing-mode protections. Use only authorized educational and homebrew development workflows.

Primary public sources: [TI-83 Plus Developer Guide](https://education.ti.com/html/eguides/discontinued/computer-software/EN/SDK-TI-83-Developer-Guide_EN.pdf), [TI-84 Plus programming support](https://education.ti.com/en/products/calculators/graphing-calculators/ti-84-plus), [CE TI-Basic programming guide](https://education.ti.com/-/media/TI-ProgGuide_EN.pdf). For CE homebrew toolchain-specific hardware information, see [CE C/C++ Toolchain hardware overview](https://ce-programming.github.io/toolchain/v13.0/static/hardware.html).

Initial profile only. Actual assembly and device tutorials require reviewed model-specific references and executable verification.
