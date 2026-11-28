# AGENTS.md

## Goal
Replace the nonfunctional Meade AutoStar #494 handbox with a Wi-Fi controller while keeping the telescope's original altitude/azimuth motors, encoders, and motor boards. Start with manual control; camera, plate solving, GoTo, and tracking are later milestones.

## Hardware
- Meade ETX-60/70-style mount (exact model/revision still to be confirmed), HBX port, not AUX.
- Wemos WROOM-02 ESP8266 with 18650 battery holder; this is not an ESP32.
- Original handbox beeps and has red backlight but no LCD characters. No confirmed motor response. Six AA cells measured 8.92 V off and 8.63 V on.
- Power the Wemos separately by USB or its own battery; share ground with the mount.

### Proposed wiring (T568B cable, verify continuity and pin numbering)
| RJ45 pin | Wire | HBX function | Wemos label | GPIO |
|---|---|---|---|---|
| 1 | White/orange | Battery supply | NOT CONNECTED | - |
| 2 | Orange | Unused in reference schematic | NC | - |
| 3 | White/green | Unused in reference schematic | NC | - |
| 4 | Blue | ALT clock | D5 | 14 |
| 5 | White/blue | Unused in reference schematic | NC | - |
| 6 | Green | AZ clock | D6 | 12 |
| 7 | White/brown | Shared data | D7 | 13 |
| 8 | Brown | Ground | GND | - |

This is a logical pin map from the upstream ETX reference, not a verified direct-wire circuit. Confirm board silkscreen/GPIO mapping and mount revision. With the handbox removed, measure pins 1, 4, 6, 7 against verified ground. Idle voltage alone does not establish compatibility, especially if the bus floats; confirm active levels and signaling with documentation/scope/logic analyzer and a safe interface. Never attach 5 V signals or the battery supply directly to ESP8266 GPIOs. Use a suitable bidirectional level interface for 5 V signaling and confirm the mount accepts the resulting levels and timing.

Upstream recommends 47k or 56k pull-ups (not ordinary 10k) for its level-converter design. If using a confirmed 3.3 V open-drain-compatible bus, each pull-up connects from its signal to 3.3 V, not in series. On a level translator, pull up each side to its appropriate verified logic rail. Resistors alone do not provide 5 V protection. Insulate all unused conductors. Wire with power off; avoid backfeeding an unpowered mount.

## Firmware / first test
- Open `firmware/hbx_diagnostic/hbx_diagnostic.ino` in Arduino IDE.
- Install the ESP8266 core via Boards Manager: https://arduino.esp8266.com/stable/package_esp8266com_index.json
- Select Generic ESP8266 Module (80 MHz, upload 115200, flash size per actual module).
- Upload over USB with the mount disconnected. Open Serial Monitor at 115200 baud.
- Once the interface is electrically verified, connect HBX and power on. Type lowercase `t` into Serial Monitor and send it to query both axes.
- Diagnostic sends only GET_MOTOR_TYPE (0x0B), using nominal 96 us half-clock timing, bounded waits, released idle lines, and no motion commands. Wi-Fi is disabled during this test. There is no confirmed expected motor-type byte; repeat readings, reject 0x00/0xFF as inconclusive, and capture traces if no valid response.
- Initial firmware is a proposed ESP8266 adaptation, not compiled or hardware-tested. It uses open-drain-style signaling whereas the upstream Wi-Fi implementation uses actively driven clock outputs and data output. Verify electrical/timing assumptions against the mount before revising the driver.
- Optional CLI build after installing the core: `arduino-cli compile --fqbn esp8266:esp8266:generic firmware/hbx_diagnostic`.

## Next steps / acceptance
1. Compile the diagnostic and verify serial output without the mount connected.
2. Confirm safe bus voltages, connector orientation, idle levels and both motor handshakes; log repeated motor IDs. Do not treat a blank handbox or battery voltage alone as proof the motor boards work.
3. Implement a separate HBX driver with bounded timeouts, motor status/encoder feedback, explicit stop, and reviewed initialization/calibration commands. Verify with traces.
4. Add a guarded low-speed, short-duration movement test for one axis at a time; keep clear of mechanical stops and keep the power switch accessible. Verify stop on each axis before enabling further motion.
5. Add a local ESP8266 web UI with up/down/left/right, speed and stop; use hold-to-move with short expiring commands, stop on lost heartbeat/disconnect and errors, no motion on boot, and no public Internet exposure. A firmware timeout is not a physical emergency stop.
6. Add tracking/alignment and camera integration only after manual motion is reliable.

## References
- https://github.com/ozarchie/EQMOD-ETX (experimental ESP32 reference; do not flash unchanged onto ESP8266)
- https://github.com/ozarchie/EQMOD-ETX/blob/master/Hardware/EQG2HBXESP32_schem.png
- https://github.com/ozarchie/EQMOD-ETX/tree/master/Software/EQG2HBXWiFi (HBXComms, ETXProtocol)
- https://github.com/ozarchie/EQMOD-ETX/tree/master/Documentation

Prefer small, independently testable changes, no unnecessary dependencies, and keep wiring docs in sync with firmware. Review upstream licensing before copying its source; this initial sketch is a standalone protocol experiment. Never claim a build, electrical test, or motor movement passed without evidence.
