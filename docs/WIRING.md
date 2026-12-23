# Wiring

Go by the names printed on the boards, not by the position of the pins. Sellers put pins in different orders. Switch the power board **off** while you plug.

## Make three Y-cables first

Cut jumper wires, solder the bare ends together and cover the joint with heat-shrink.

| Cable | One plug goes to | The other plugs go to |
|---|---|---|
| A, 5 V | power board HEAD `5V` | XIAO `5V` and amplifier `Vin` |
| B, 3.3 V | XIAO `3V3` | screen `VCC`, `RES` and `BLK` |
| C, ground | power board J9 `G`, next to `SV` | screen `GND`, screen `CS` and amplifier `GND` |

## Single wires

| From | To | What it does |
|---|---|---|
| Power board HEAD `G` | XIAO `GND` | Ground |
| Power board HEAD `DA` | XIAO `D4` | Data to the board |
| Power board HEAD `CL` | XIAO `D5` | Clock to the board |
| Power board J9 `SV` | XIAO `D2` | Head servo |
| Power board `PL` | XIAO `D0` | Left motor speed |
| Power board `PR` | XIAO `D1` | Right motor speed |
| Screen `SCL` | XIAO `D8` | Screen clock |
| Screen `SDA` | XIAO `D10` | Screen data |
| Screen `DC` | XIAO `D9` | Screen command/data |
| Amplifier `BCLK` | XIAO `D6` | Sound clock |
| Amplifier `LRC` | XIAO `D7` | Sound left/right |
| Amplifier `DIN` | XIAO `D3` | Sound data |
| Speaker, two wires | Amplifier `+` and `−` pads (soldered) | Either way round |

## Power board plugs

| Plug | Goes to |
|---|---|
| `BAT` | Battery. **The battery's + must be on the board's + mark.** Sellers wire this plug both ways, so check with a multimeter |
| `MOT L`, `MOT R` | Motors. If a track runs backwards, change `MOT_L_FLIP` or `MOT_R_FLIP` in the program |
| `EDGE L`, `EDGE R` | Edge sensors: `V` to VCC, `G` to GND, `S` to DO. AO stays empty |
| `TILT` | Servo plug, brown wire on `G` |

Leave the XIAO's memory card slot empty. It shares two pins with the screen.
