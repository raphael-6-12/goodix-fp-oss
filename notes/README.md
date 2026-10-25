# Goodix FOD project notes

- `CLEANROOM.md` records provenance and clean-room boundaries.
- `fp-re/` keeps the earlier Goodix protocol specification and its RE ledger.
- `docs/contracts/` is the contract source of truth, including symbols,
  protocols, IPC, factory commands, packaging, and kernel interfaces.
- `docs/callflow/` contains the Mermaid call-flow diagrams.
- `docs/ioctl-inventory.md` inventories kernel and sysfs interactions.
- `libarm-proxy.md`, `libhvx-proxy.md`, `libgf-hal.md`, and
  `fingerprint-goodix-fod.md` describe the corresponding OSS source trees and
  local build commands.

The project documentation is kept here; implementation sources remain in the
peer `oss/lib*` directories.

Unlinked paths in the project notes are relative to the repository root unless
they begin with `./` or `../`.
