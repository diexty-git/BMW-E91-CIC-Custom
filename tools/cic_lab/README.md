# CIC Lab
Local non-commercial test bench for BMW CIC. The UI and lifecycle service are maintained here; the pinned IDEmu engine and patched QEMU SH7785 are replaceable dependencies, subject to their own licenses.
## Start from source
From the repository root, use `cd tools`, then `python -m cic_lab.server --engine /path/to/IDEmu --work /path/to/private-work`. The engine must contain the native QEMU build. Python 3.12 recommended. Add `--headless` for file-only guest mode without controller transport. Open http://127.0.0.1:8767/.
Use a dedicated private folder for SWFL inputs. No physical CIC connection, guest network, firmware publishing, plugin execution or DDE activation. Review-only ZIPs are never unpacked or executed. Reports are local; inspect and redact before sharing.
See docs/design/cic-lab.md for architecture and constraints.
