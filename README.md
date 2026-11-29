# BTicino SCS ESPHome Bridge

ESPHome firmware for connecting an ESP32-C3 to a BTicino SCS two-wire bus and Home Assistant.

![PCB render](images/pcb-render.png)

## Features

- Receive and decode selected SCS telegrams.
- Send switch, dimmer, shutter and door-unlock commands.
- Test the captured MOD=7 intercom group-call sequence.

This is experimental hobby hardware. It does not carry intercom audio or video;
check the wiring and GPIO assignments against your own board.

## Setup

1. Install ESPHome.
2. Copy `firmware/secrets.yaml.example` to `firmware/secrets.yaml` and fill in your values.
3. Check the GPIO assignments in `firmware/bticino_scs_example.yaml` against your hardware.
4. Validate and compile:

   ```sh
   esphome config firmware/bticino_scs_example.yaml
   esphome compile firmware/bticino_scs_example.yaml
   ```

## Hardware files

The exported schematic, Gerbers, plated drill file and a provisional BOM are in
`hardware/`. The Altium project files (`.PrjPcb`, `.SchDoc`, `.PcbDoc`) were not
included in the supplied export, so the editable source is still missing.
The BOM marks unspecified parts and footprints as `TBD`; verify it against the
native Altium design before ordering or calling it a complete production BOM.

## License

- Firmware and software: MIT, see [`LICENSES/MIT.txt`](LICENSES/MIT.txt).
- Hardware design: CERN-OHL-W-2.0, see [`LICENSES/CERN-OHL-W-2.0.txt`](LICENSES/CERN-OHL-W-2.0.txt).

## Reference

The project layout and publishing approach were inspired by
[Mat931/esp32-doorbell-bus-interface](https://github.com/Mat931/esp32-doorbell-bus-interface).
That project targets ABB/Busch-Welcome; this project targets BTicino SCS.
