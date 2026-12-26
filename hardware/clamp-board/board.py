"""Clamp board: brings the second and the third current clamp to the motor control unit. It is soldered onto the
EXTENSION pins of the unit's board. x and y are the case's own, as on that board."""
from boardkit import Board, run
b = Board("clamp_board", "Clamp board for the motor control unit",
          outline=[(-22.0, 47.2), (-13.4, 47.2), (-13.4, 51.0), (-7.9, 51.0), (-7.9, 77.6), (-22.0, 77.6)],
          radius=0.6, date="2026-12-26",
          texts=[("2", -11.6, 67.85, {"size": 0.9}), ("3", -15.1, 67.85, {"size": 0.9}), ("SCREEN", -18.8, 67.85, {"size": 0.8})],
          fed=("+3V3",),
          notes=["Sits on the EXTENSION pins of the motor control unit's board. Clamp 1 stays on that board's terminals A and B.",
                 "The common wire of all three clamps goes to terminal B there, which rests at half of the 3.3 V supply.",
                 "R3 and R4 pull an open input to GND, so that a broken wire looks different from a motor without current.",
                 "The port expander on the unit's board selects U1 through pin 6 (LOW). R5 keeps it off until then."])
b.add("J1", "Connector_Generic:Conn_02x04_Odd_Even", "boodskap:Holes_for_pins_from_below_2x04", "TO THE UNIT",
      {1: "+3V3", 2: "GND", 3: "SCK", 4: "MISO", 5: "MOSI", 6: "ADC_CS", 7: None, 8: None}, (-17.6, 56.6), 0,
      "no part: holes for the unit's pins", "Eight holes. The EXTENSION pins of the unit's board are soldered in here", "Unit", bom=False)
B = "Two current clamps"
b.add("J2", "Connector_Generic:Conn_01x03", "TerminalBlock_Phoenix:TerminalBlock_Phoenix_PT-1,5-3-3.5-H_1x03_P3.50mm_Horizontal", "CLAMPS 2, 3",
      {1: "CLAMP_2", 2: "CLAMP_3", 3: "GND"}, (-11.6, 71.9), 180, "PT 1,5/ 3-3,5-H", "Screw terminal, 3 poles, 3.5 mm, at most 9 mm high", B)
b.add("D1", "Power_Protection:USBLC6-2SC6", "Package_TO_SOT_SMD:SOT-23-6", "USBLC6-2SC6", {1: "CLAMP_2", 2: "GND", 3: "CLAMP_3", 4: "CLAMP_3", 5: None, 6: "CLAMP_2"},
      (-12.9, 65.25), 0, "USBLC6-2SC6", "Protection against static and surges for two wires, SOT-23-6", B)
b.res("R3", "10M", {1: "CLAMP_2", 2: "GND"}, (-9.5, 65.5), 90, block=B)
b.res("R4", "10M", {1: "CLAMP_3", 2: "GND"}, (-16.8, 65.5), 90, block=B)
b.res("R1", "10k", {1: "CLAMP_2", 2: "ADC_2"}, (-20.9, 65.5), 270, block=B)
b.res("R2", "10k", {1: "CLAMP_3", 2: "ADC_3"}, (-18.9, 65.5), 270, block=B)
b.cap("C1", "10nF", {1: "ADC_2", 2: "GND"}, (-20.5, 61.4), 270, block=B)
b.cap("C2", "10nF", {1: "ADC_3", 2: "GND"}, (-18.0, 61.4), 270, block=B)
B = "Converter"
b.add("U1", "Analog_ADC:MCP3202", "Package_SO:SOIC-8_3.9x4.9mm_P1.27mm", "MCP3202", {1: "ADC_CS", 2: "ADC_2", 3: "ADC_3", 4: "GND", 5: "MOSI", 6: "MISO", 7: "SCK", 8: "+3V3"},
      (-11.75, 60.8), 0, "MCP3202-CI/SN", "12-bit converter with two inputs, SPI, SOIC-8", B)
b.cap("C3", "100nF", {1: "+3V3", 2: "GND"}, (-11.0, 57.0), 0, block=B)
b.res("R5", "100k", {1: "+3V3", 2: "ADC_CS"}, (-11.0, 54.7), 0, block=B)
run(b)
