# BTicino SCS ESPHome Bridge

ESPHome firmware for connecting an ESP32-C3 to a BTicino SCS two-wire bus and Home Assistant.

![PCB - lato componenti](images/SCS_BTICINO_FRONT.png)

![PCB - lato saldature](images/SCS_BTICINO_BACK.png)

## Features

- Receive and decode selected SCS telegrams.
- Send switch, dimmer, shutter and door-unlock commands.
- Test the captured MOD=7 intercom group-call sequence.

This is experimental hobby hardware. It does not carry intercom audio or video;
check the wiring and GPIO assignments against your own board.

## Setup

1. Install ESPHome.
2. Create a `secrets.yaml` file in the repository root with your Wi-Fi credentials
   and a unique API encryption key:

   ```yaml
   wifi_ssid: "YOUR_WIFI_SSID"
   wifi_password: "YOUR_WIFI_PASSWORD"
   fallback_password: "CHOOSE_A_PASSWORD"
   bticino__api_key: "YOUR_BASE64_ENCRYPTION_KEY"
   ```

   Generate the encryption key with `openssl rand -base64 32`. The root
   `.gitignore` excludes `secrets.yaml`; do not commit your credentials.

3. The BTicino SCS component is loaded automatically from this GitHub repository
   (the `main` branch); no local component installation is needed.
4. Validate and compile:

   ```sh
   esphome config bticino_scs_example.yaml
   esphome compile bticino_scs_example.yaml
   ```

## Hardware files

The editable KiCad project, board, schematics and custom footprint library are
in `hardware/kicad/`. Current Gerber and drill exports and the KiCad BOM are in
`hardware/fabrication/`. Open `hardware/kicad/SCS_BTICINO.kicad_pro` with KiCad
10 or newer. The schematic is also available as
[PDF](hardware/kicad/scs.pdf). Check the fabrication exports and component
sourcing before manufacturing.

## Assembled boards

I sell fully assembled boards. For availability and details, contact
[marcibr20@gmail.com](mailto:marcibr20@gmail.com).

## License

- Firmware and software: MIT, see [`LICENSES/MIT.txt`](LICENSES/MIT.txt).
- Hardware design: CERN-OHL-W-2.0, see [`LICENSES/CERN-OHL-W-2.0.txt`](LICENSES/CERN-OHL-W-2.0.txt).

## Reference

The project layout and publishing approach were inspired by
[Mat931/esp32-doorbell-bus-interface](https://github.com/Mat931/esp32-doorbell-bus-interface).
That project targets ABB/Busch-Welcome; this project targets BTicino SCS.
