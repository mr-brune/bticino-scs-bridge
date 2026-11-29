# Fabrication exports

- `gerber/`: copper, solder-mask, silkscreen, paste and mechanical Gerber layers.
- `drill/`: plated Excellon drill file.
- `BOM.csv`: provisional per-board component list. `TBD` entries need checking
  against the native Altium source before ordering.

The quantities in `BOM.csv` are per board, not the supplier pack quantities.
No assembly plan or pick-and-place file is included. Confirm these exports match
the final Altium revision before manufacturing.
