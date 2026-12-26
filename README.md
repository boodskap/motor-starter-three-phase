# Three-Phase Motor Starter

Starts and stops a three-phase motor from a web page, by LoRa radio, and watches all three phases. An electrician builds the starter panel from bought, rated parts: breaker, contactor, overload relay and phase relay. Our 24 V unit only works two bought relays in the panel's control circuit and never carries mains voltage. You can print and build the unit yourself.

![Cutaway of the unit on a wall above the starter panel, with its battery, control board, clamp board and three cables](docs/images/cutaway.png)

The main circuit board:

![Top and bottom of the circuit board](docs/images/pcb.png)

![The board with the radio boards on it](docs/images/pcb_assembled.png)

The small clamp board:

![Top and bottom of the clamp board](docs/images/clamp_board.png)

![The clamp board with its parts](docs/images/clamp_board_assembled.png)

> [!NOTE]
> This is an open-source prototype, shared for you to build, learn from and improve. The programs are tested on a computer, and trying them on real boards is the next step. Please review the design for your own needs and use it at your own discretion. If you build one, we'd love to hear how it goes.
>
> **This product works with mains power or safety. Have a qualified person check it before use, and don't rely on it as your only protection.**

> [!CAUTION]
> - **A motor that starts by itself can kill.** Only for motors where nobody can reach a moving part: guards closed, and a sign "This motor can start at any time without warning".
> - **A motor can run backwards** when two phases are swapped, at the panel or by the electricity company. The phase relay is not optional here.
> - **Never for** cranes, hoists, lifts, presses, saws, mixers, conveyors, or any machine that people reach into, and never in explosive areas.
> - **A stop by radio is not an emergency stop.** Radio can fail. The red button, the emergency stop and the isolator at the motor have to work without this unit, and do in the wiring below.
> - **Before anybody touches the motor or the pump: isolator off, locked, and proved dead.** The selector on Off is not enough.
> - **The panel carries 415 V.** The work inside is for a licensed electrician.

## Who it is for

Farms, housing societies, water works, factories and commercial buildings with three-phase induction or submersible motors for pumps, fans, blowers or compressors. It starts the motor directly on the line ("DOL"), which suits **about 1 to 7.5 HP**. How big a motor you may start this way depends on its nameplate and on your electricity company, so ask them first. Above about 5 HP, many ask for a star-delta starter or a soft starter.

If you already have a good starter with push buttons, the [motor starter add-on](https://github.com/boodskap/motor-starter-addon) needs fewer parts, but it does not compare the three currents.

## What it does

- **Starts and stops from the [LoRa Receiver's](https://github.com/boodskap/lora-receiver) web page** on your Wi-Fi, or with a wireless button.
- **From anywhere through [Boodskap](https://boodskap.io)**, an IoT platform, if you [switch that on](https://github.com/boodskap/lora-receiver#from-boodskap-from-anywhere) for this motor on the receiver's page. It is off at first. Orders over LoRaWAN are not possible yet.
- **By itself, if you set a rule** on the receiver's page, such as "start when the tank is low".
- **Watches the phases twice.** A phase relay in the panel looks for a missing phase and a wrong phase order before the contactor. Three clamps look behind it, where a burnt contact or a loose wire can take a phase away.
- **Stops the motor within about 4 seconds** when one phase carries far less current than the others, on Remote. That needs about 2 A or more in the good phases. It covers a start on two phases too, when the motor hums and does not turn.
- **Tells the truth about the motor.** "Running" comes from the contactor's own contact, never from the order. The page shows the amperes of each phase.
- **Fails towards off.** The motor can run only while a "permit" relay is held. If the program hangs, the supply goes or a wire to that relay breaks, it lets go.
- **Stays off after a power cut** or a restart, until somebody starts it again.
- **Protects the motor from the page:** rest between starts, most starts in a day, longest run, off when a pump seems to run dry, off when the receiver is not heard for 15 minutes.
- **Respects the red button.** After somebody pressed it, or the overload relay tripped, or the clamps found a phase missing, or the motor did not start or stop as told, the page can't start the motor until somebody has turned the selector at the motor away from Remote and back.
- **Has a Local / Off / Remote selector at the motor.** On Local the green and red buttons work by themselves and the unit is out of the circuit. The phase relay and the overload relay protect the motor in every position.
- **Refuses strangers.** Each unit makes its own secret key. A recorded or delayed start order does nothing.

```mermaid
flowchart LR
  W[Receiver's web page] -- start, stop --> R[LoRa receiver]
  R -- LoRa --> U[Motor control unit, 24 V]
  U -- permit and start relays --> S[Starter panel, bought parts]
  S --> M[Motor]
  S -- contactor, overload, phase relay, three currents --> U
```

## How it fits together

![Exploded view of the unit with every printed part and board named](docs/images/exploded.png)

The pictures are drawn from the 3D model. The panel stands for whatever the electrician builds. The board is simplified, and the magnetic contacts, screws and most wires are not drawn. The case is 84 × 121 × 24 mm. Its words stand upright when it hangs with its cables downward.

## Parts and cost

About **₹6,500** for the unit and very roughly **₹14,000 to ₹20,000** for the panel's parts, before delivery and work. Prices were on Indian shops' pages in December 2026, and those marked "est." are our estimates. The home receiver is separate and costs about ₹3,100. One receiver serves all your units and sensors.

**The unit**

| Part | About ₹ |
|---|---|
| Seeed XIAO nRF52840 with Wio-SX1262 radio and antenna, sold as a kit ([Robocraze](https://robocraze.com/products/seeed-studio-xiao-nrf52840-module-wio-sx1262-kit-for-meshtastic)) | 1,519 |
| Recom R-78HB5.0-0.5L converter, 9 to 72 V in, 5 V out (DigiKey India) | 1,423 |
| MCP23S17-E/SO port expander ([ElectronicsComp](https://www.electronicscomp.com/mcp23s17-e-so-microchip-i-o-expander-16-bit-serial-spi-18-v-55-v-soic-28-pins), ₹177 + GST) | 209 |
| All other small parts of the [parts list](hardware/pcb/fabrication/motor_control_unit_parts_list.csv), with the two screw terminals | 450 (est.) |
| Circuit board, four layers, your share of a small order | 350 (est.) |
| **Three** SCT-013-030 current clamps, 30 A / 1 V ([ElectronicsComp](https://electronicscomp.com/sct-013-030-30a-non-invasive-ac-current-sensor-clamp-sensor), ₹375 + GST). All three of the same type, **with a 1 V output**. Never one with a mA or 5 A output | 1,329 |
| Small parts of the [clamp board](hardware/clamp-board/fabrication/clamp_board_parts_list.csv): MCP3202-CI/SN converter, USBLC6-2SC6, a 3-pole screw terminal, resistors and capacitors | 350 (est.) |
| Clamp board, two layers, your share of a small order | 100 (est.) |
| LiPo cell 103450, 3.7 V 1800 mAh, with protection board, **at most 50.5 mm long with that board**: measure it, and never press a longer one in ([Probots](https://probots.co.in/3-7v-1800mah-lipo-battery-103450-open-ended.html)) | 339 |
| TP4056 charger board, USB-C, with protection: B+, B−, OUT+ and OUT− pads ([Robocraze](https://robocraze.com/products/tp4056-battery-charger-c-type-module-with-protection-1)). Or our own [board with a temperature sensor](https://github.com/boodskap/lora-receiver/tree/main/hardware/battery-pack-pcb), which nobody has made or tested yet | 18 |
| Magnetic spring contact pair, 2-pin ([Probots](https://probots.co.in/2p-magnetic-spring-loaded-pogo-pin-male-female-connector-socket-2-54-mm-pitch-dip.html)) | 149 |
| Screws: 4 pan head M2 × 5 (board), 4 pan head M2.5 × 10 (cable bars), 3 pan head M2.5 × 8 (pack's cover), 4 countersunk M2.5 × 8 (lid), 4 pan head wall screws 4 mm thick, with plugs | 50 (est.) |
| About 100 g of PETG or ASA filament | 110 (est.) |

> **The battery cell's length:** ask the shop for it or measure it before you buy several: many are 51 to 54 mm and do not fit. Never press, bend or fold a cell to make it fit. If yours is longer, take type 103048 (48 x 30 x 10 mm, about 1500 mAh) or 103040 (40 x 30 x 10 mm, 1200 mAh), also with a protection board. The battery then lasts about a sixth or a third less.

**The starter panel, bought and built by the electrician**

| Part | What to ask for | About ₹ |
|---|---|---|
| QS, isolator | three poles, for motors, with a handle that takes a padlock | 1,500 (est.) |
| Q1, motor breaker | three poles, set to the motor. With a breaker for wiring only, ask which type and size suits the motor's start | 2,500 (est.) |
| KM, contactor | category **AC-3**, at least 1.25 times the motor's nameplate current at 415 V, coil for the control voltage, one free normally open contact, which holds. The one for M is a part of its own, below | 1,500 (est.) |
| F1, overload relay | range around the nameplate current, class 10, trips on a lost phase, **manual reset** | 1,500 (est.) |
| PH, phase relay | must see **a missing phase and a wrong phase order**. Many "single phasing preventers" see only the first, so read the data sheet. One normally open contact, closed while all is good, rated AC-15 for the contactor's coil, and a data sheet that names its largest fuse. Such as the L&T SM301 ([mgckart](https://www.mgckart.in/products/lauritz-knudsen-sm301-single-phasing-preventor-415v-ma51bc)), if its data sheet confirms the phase order | 1,220 |
| Fuses | three small ones, or a three-pole breaker, for **the taps to PH**, right where they leave the main wires. PH's maker says how big. One **control fuse, 2 A at most**, also right at the main wires, like the breaker of the 24 V supply, and never bigger than the data sheets of PH, K1, K2, S1, F1 and the buttons allow for their contacts. A short would weld them otherwise | 600 (est.) |
| Green button, red button, emergency stop if needed | rated AC-15 for the contactor's coil. The red ones open the circuit by force ("positive opening") | 500 (est.) |
| S1, selector | 22 mm, three positions that stay, left - 0 - right, with **four** normally open contact blocks: one that closes at the left, three at the right. Rated AC-15 for the contactor's coil. One of the three carries 24 V, so its circuit needs protective separation from the others. Label it LOCAL, OFF, REMOTE | 700 (est.) |
| K1, permit relay | 24 V DC coil of at most 40 mA, **two** changeover poles, contacts rated for the control voltage and the contactor's coil (see below), **reinforced insulation (protective separation) between coil and contacts**, with socket | 500 (est.) |
| K2, start relay | the same, one pole is enough | 500 (est.) |
| K3 and K4, "overload healthy" and "phases good" relays | two of the same: **coil for the control voltage**, such as 230 V AC, reinforced insulation between coil and contacts, one changeover pole that also switches 24 V DC at 5 mA well (gold-plated or bifurcated contacts) | 1,000 (est.) |
| Extra auxiliary contact on the contactor | normally open, rated for 24 V DC at 5 mA, **in a block of its own with nothing else on it**, with protective separation from the main contacts and from the 230 V holding contact | 200 (est.) |
| 24 V DC supply | certified, isolated output (SELV), DIN rail, **0.3 to 1 A, never more**, such as Mean Well HDR-15-24 ([DigiKey India](https://www.digikey.in/en/products/filter/industrial-din-rail-power-supplies/1064), ₹1,110 before tax), with its own small breaker. Fed **between the isolator and the contactor, never from before the isolator**. **Its input is 230 V: one phase and neutral, or the control transformer, in front of PH's contact. Never two phases,** unless its data sheet allows 415 V. Its minus is not joined to earth | 1,310 |
| Control transformer to 230 V, with its fuses, one side joined to earth | only if the panel has no neutral, or if the contactor coil is for 415 V | 1,200 (est.) |
| Suppressor across the contactor's coil | the one that the contactor's maker sells for it, if it has none | 150 (est.) |
| Eight-core cable, 6 to 6.5 mm thick outside, 0.2 mm² or more per core, and a two-core cable of the same thickness | at most 10 m | 400 (est.) |
| Four-core cable for the clamps, about 4.1 mm thick outside, such as LiYY 4 × 0.14 mm², and a four-way terminal strip | at most 10 m. The hole in the case is 4.2 mm. You can drill it to 5 mm at most. Inside the panel, the clamps' leads run beside 415 V wires, so they need a sleeve made for that voltage. A screen helps beside big cables | 300 (est.) |
| Earth-leakage protection, if the supply has none yet | type and trip current by the electrician and the local rules, above all for a pump | 3,000 (est.) |
| Panel box with earth bar, ducts and signs | metal or plastic, closed | 2,000 (est.) |

**How big for which motor?** The nameplate decides. As a rough guide at 415 V:

| Motor | Running current, about |
|---|---|
| 1 HP | 1.8 A |
| 2 HP | 3.5 A |
| 3 HP | 5 A |
| 5 HP | 7.5 to 8 A |
| 7.5 HP | 11 A |

Submersible motors often take more. At the start, a motor takes 6 to 8 times its running current for a moment. The breaker, the contactor and the cables have to stand that.

**Do PH, S1, K1 and K2 suit your contactor?** They, the red button, the emergency stop and F1's contact all switch its coil. Compare the contactor coil's pull-in and holding power (VA, in its data sheet) with the relay's rating **for AC-15**, not with its "10 A". If a relay is too small, its contact can weld. A welded K1 makes a stop by radio do nothing. A welded PH makes the phase relay do nothing. Use a small contactor between them if in doubt.

**No neutral, or a contactor coil for 415 V?** Then the electrician adds a control transformer to 230 V. Ordinary plug-in relays end at 250 V and must not switch 415 V. **Join one side of the 230 V winding to earth: the side where the coils of KM, K3 and K4 end.** The fuse and all contacts go into the other side. Without that, two faults to earth can bridge the red button, and the motor starts or runs on. With a supply from phase and neutral it is the same: no fuse and no contact in the neutral.

## Printing

> [!TIP]
> Measure the spring contacts, the charger board, the battery cell and your cables before you print. If yours differ, change `contact_l`, `contact_w` and `cable_d` in [`case.part.txt`](hardware/source/case.part.txt) and `board_l` in [`pack.part.txt`](hardware/source/pack.part.txt). A cable that is too thin for the bar needs a layer of heat-shrink tube.

Use PETG or ASA and 0.2 mm layers. Do not use PLA, because the charger gets warm and the latch bends often. The files already lie the right way up. Nothing needs supports.

| File in [`hardware/stl`](hardware/stl) | Copies | Walls | Infill |
|---|---|---|---|
| `case.stl` | 1 | **6** | **50%** |
| `lid.stl` | 1 | 4 | 30% |
| `pack_shell.stl` | 1 | 4 | 30% |
| `pack_cover.stl` | 1 | 4 | 60% |
| `cable_bar.stl` | 2 | 4 | 100% |

[`motor_control_unit_plate.3mf`](hardware/motor_control_unit_plate.3mf) holds the parts together, and [`motor_control_unit.step`](hardware/motor_control_unit.step) is for changing them in a CAD program.

**In a computer simulation** at 40 °C, a case printed like this and held by all four wall screws carried these brief loads:

| Load | How many times over |
|---|---|
| 60 N (6 kg) pull on the panel cable | 3.4 |
| 60 N pull on the supply cable | 4.9 |
| 50 N tug at either cable, away from the wall | 2.1 |
| 20 N pull on the lid | 11 |

These are estimates and not physical tests. The tug away from the wall is the weak one, so clip the cables to the wall close to the case. Print the battery pack first and try its latch, because its release was calculated and not tried.

## Wiring

![Wiring diagram: the 24 V side with three clamps, the motor circuit, and the control circuit with the phase relay in front](docs/images/wiring.png)

There is also a [PDF to print](docs/wiring_diagram.pdf). Contact numbers are the usual ones. Follow those on your parts.

**Terminal PANEL, 24 V only**

| Terminal | Goes to | Closed or on means |
|---|---|---|
| 24 | **plus:** the A1 side of both coils, and one side of the contacts below. Both 24 terminals are the same. **Take it only from here.** The contacts numbered 24 on S1 and K1 carry mains | |
| P | coil of K1, A2 side | the motor may run |
| S | coil of K2, A2 side. A relay or socket with a diode or light works only this way round | start, for under a second |
| R | S1, a contact that closes on Remote | orders are allowed |
| M | contactor KM, free normally open contact | the contactor is in |
| T | K3, normally open contact | overload relay healthy, control voltage there |
| V | K4, normally open contact. **Never bridge V to 24 in this product** | the phase relay finds all phases good |
| A | clamp 1, one wire | |
| B | the **second wire of all three clamps** | |

**Clamp board**

| Terminal | Goes to |
|---|---|
| 2 | clamp 2, its other wire |
| 3 | clamp 3, its other wire |
| SCREEN | the screen of the clamps' lead, if it has one. **Only a screen, never a clamp wire.** Leave its other end open. |

The clamps end on a terminal strip in the panel's 24 V part. From there one four-core lead, **a cable of its own**, goes to A, B, 2 and 3. It does not matter which way round a clamp sits, or which phase it is on.

**In the motor circuit** (415 V): isolator QS, breaker Q1, contactor KM, overload relay F1, motor. **PH looks at the three phases between Q1 and KM,** so it also sees when one pole of the breaker fails. Its three thin wires get their fuses right at the main wires. Keep the piece before the fuses short and away from other metal. Clamps 1, 2 and 3 go round the three wires behind F1.

**In the control circuit** (230 V), from its fuse to the contactor's coil:

1. PH's contact comes first and carries the whole circuit. K4's coil goes behind it. Then comes the overload relay's normally closed contact 95-96, with K3's coil behind it. Both coils end at the other side of the control supply.
2. Then come the emergency stop, if there is one, and the red button. Every way to start lies behind them.
3. Then the path splits. **S1 Local** leads straight to the green button. **S1 Remote** (contact 23-24) leads through pole 1 of K1 to the same point.
4. The holding contact of the contactor stays across the green button.
5. K2 has a path of its own: **a second Remote contact of S1 (33-34), then pole 2 of K1, then K2,** to the contactor's coil. So a stuck K2 alone can't start the motor, and neither can both relays on Local. Don't save that second contact by joining it to the first one: on Local, current would then run backwards through pole 1.

### Why it is wired like this

- PH's contact is in the circuit itself, and not only an input of our unit. So a lost or swapped phase stops the motor on Local too, and with our unit broken or switched off.
- Every contact that the unit reads is closed when things are good, so a broken wire looks like a fault and stops the motor. A clamp is different: a broken clamp wire is reported as `sensor_fault`, and the motor keeps running, because PH and F1 still protect it.
- The permit relay is held by two transistors in series. Each needs its input to change 500 times a second, which only a working program does. The relay should let go within about a second of a hang, by calculation.
- With the selector on Local, the paths through both relays are open, so the unit is meant to have no say. The test on the table proves it.
- The clamps' lead stays out of the panel cable. A short from P to a clamp wire, to SCREEN or to the supply's minus could hold K1.
- The battery feeds only the radio, so that a power cut is reported. It can't hold a relay.

## What can still go wrong

| What happens | What the design does |
|---|---|
| The unit loses power, hangs or restarts | K1 lets go and the motor stops. It stays off |
| The unit's radio part stands still, while the rest works on | No order would get through any more, so K1 lets go within about a minute and the motor stops |
| The wire at P touches the supply's minus | It is like a stuck K1: **a stop by radio does nothing.** At S, it is like a stuck K2. That is why the supply's minus must not be joined to earth, or a chafed wire on the panel's metal does the same |
| The receiver or the radio fails | The motor stops after `link_loss_min`, 15 minutes at first |
| Somebody presses the red button and the page says Start | Refused until the selector was turned away from Remote and back. A press while the motor is off can't be seen, and **a press is forgotten if the power goes within 2 seconds of it.** So whoever presses it also turns the selector to Off |
| A short dip in the mains drops the contactor | The unit waits 0.15 seconds to see whether PH or the supply went too. A dip that only the contactor feels is still taken for the red button, and then somebody has to go there |
| Power cut and return | Stays off. The unit reports the cut from its battery |
| Overload relay trips and resets itself | Stays off until the selector was turned away from Remote for a second, **with the overload relay already reset**. Set the overload relay to **manual** reset all the same |
| The 24 V wire to all the panel's contacts is loose | K1 lets go and stays off. What was locked stays locked, because the selector only counts while T and V are closed |
| **Only the wire at R is loose** | K1 lets go too. But the unit takes that for the selector, so after a second it releases a lock. **Have a panel that stops now and then for no reason looked at, with the isolator locked** |
| **A phase is lost before the contactor** | PH opens after its own delay and the motor stops, on Local and Remote. This delay can be long: 7 seconds is given for the SM301. While the motor runs, it feeds some voltage back into the lost phase, and some phase relays see nothing then. The clamps and F1 are the second and third look |
| **A phase is lost behind PH**: burnt contact, loose wire, broken cable | On Remote, the clamps show it, and K1 lets go within about 4 seconds. The page shows `supply_fault`, and the selector has to be turned away from Remote and back. On Local, only the overload relay trips, more slowly |
| Two phases are swapped before the panel | PH does not close, and nothing starts. **Swapped behind PH, nobody notices:** check the direction after every work on the motor's wires |
| A clamp's wire breaks | Reported as `sensor_fault`. The motor runs on, and the clamps don't watch the phases until it is mended |
| A clamp falls off, or its two wires touch | It looks like a lost phase, so the motor stops |
| Two clamps are on the same wire | **The unit can miss a lost phase.** Only following the wires with the eye finds it (step 10). The test with an empty clamp does not |
| The motor takes less than about 1 A | The currents are not compared. PH and F1 still work |
| PH's contact sticks | The motor starts with a phase missing or runs backwards. The clamps see the missing phase, but nothing sees the wrong order. Test PH every three months |
| **K2 sticks** | The red button stops the motor, but if you let go too early, it can run again for up to a second. By then the unit has taken K1 away, and it stays off. After a very short tap, under about 0.2 seconds, it can simply run on, and the unit notices nothing. **Hold the red button for 2 seconds, and turn the selector to Off.** Nothing reports a stuck K2, so test it (below) |
| The contactor's holding contact or the green button sticks | On Local, **the motor starts by itself** when the red button is let go, when the power or a phase comes back, or when somebody turns the selector to Local. On Remote it starts only with an order, but there a short tap on the red button can let it run on. The electrician tests for it (below) |
| **A control wire behind the red button touches a live wire** | **The motor can start by itself, and in the worst place only the isolator stops it.** The red button, the emergency stop, the overload relay, PH and the selector may do nothing any more. Lock the isolator until the wire is repaired. **Lead all wires behind the red button apart from those that are always live.** The tests of the red button, when fitting and later, show it |
| The Local contact of the selector sticks | **The green button starts the motor in every position, even on Off. The selector no longer stops it, and a stop by radio may not either.** The red button and the isolator still do. On Remote the unit reports `not_obeyed`. The electrician tests for it (below) |
| **K1's contact sticks** | **A stop by radio does nothing, and the green button can start the motor on Remote.** The unit reports `not_obeyed`. The red button, the selector and the isolator still work, and after them the page can't start the motor until the selector was turned away from Remote and back |
| **The contactor itself sticks** | **Nothing but the isolator or breaker stops the motor.** The unit reports `not_obeyed`. It does that only after a stop from the page or by itself, with the selector left on Remote. If the motor runs on after the red button or on Off, no alarm comes. **Lock the isolator until the contactor has been changed: when it is switched on again, the motor runs at once.** If only one of its poles sticks, the contact at M can open all the same, and the unit knows it only from the clamps. When in doubt, check the motor there |
| The wire at M breaks while the motor runs | The unit stops it, and reports `not_obeyed` if the clamps still see current |
| Somebody holds the red button, or has latched the emergency stop, while the page says Start | Nothing starts. The unit reports `not_obeyed`, and refuses further starts until the selector was turned away from Remote and back |
| Somebody turns the selector to Remote while the page has no order | Nothing starts |

## Circuit boards

The pictures of the boards are [at the top of this page](#three-phase-motor-starter).

This product needs both circuit boards. The first is the [motor control unit's board](hardware/pcb), the same in this whole family. The permit circuit is too important for a perfboard version, so we don't give one.

> [!IMPORTANT]
> These boards have been designed and checked on a computer only. Nobody has made or tested one. Have someone qualified review them before you order.

**Try the shapes on paper first.** Print the paper templates on A4 at 100 % ("Actual size"): [Motor control unit, 24 V only](hardware/pcb/fabrication/motor_control_unit_paper_template.pdf), [Clamp board for the motor control unit](hardware/clamp-board/fabrication/clamp_board_paper_template.pdf). Check the rulers, stick each page on card, cut it out and lay it where the board goes. They show the outline, the screw holes and the height, not the circuit.

| In [`hardware/pcb`](hardware/pcb) | For |
|---|---|
| `motor_control_unit.kicad_pro`, `.kicad_sch`, `.kicad_pcb` | Changing the board in KiCad 9 |
| [`motor_control_unit_gerbers.zip`](hardware/pcb/fabrication/motor_control_unit_gerbers.zip) | The board maker. Order **4 layers**, 1.6 mm, lead-free finish |
| [`motor_control_unit_parts_list.csv`](hardware/pcb/fabrication/motor_control_unit_parts_list.csv), [`motor_control_unit_placement.csv`](hardware/pcb/fabrication/motor_control_unit_placement.csv) | Having the small parts fitted. Choose the shop's part numbers yourself, and check each part's direction in the maker's preview |
| [`motor_control_unit_schematic.pdf`](hardware/pcb/fabrication/motor_control_unit_schematic.pdf), [`motor_control_unit_assembly_drawing.pdf`](hardware/pcb/fabrication/motor_control_unit_assembly_drawing.pdf) | Building and reviewing. The drawing has every part's name. Some did not fit on the board itself |

**Assembly of the main board:**

1. Have the board maker solder the small parts, or do it yourself with the assembly drawing. Then solder the converter, the capacitor (mind its plus), the terminals and the plugs.
2. Solder a short stiff wire to each BAT pad under the XIAO, standing straight down. Plus and minus are marked on the XIAO and on the board. Put the XIAO on with these wires through the two inner holes. Check that they touch nothing else, solder the 14 pins and then the two wires, and cut them short.
3. Solder two rows of 7 pins for the radio board. Plug it on **face down, with its button at the end marked BUTTON**. The wrong way round puts the supply on the wrong pins. Never plug it straight onto the XIAO here. Fit the antenna.
4. Check with a meter that BAT+ and GND, 3V3 and GND, 5V and GND, and SUPPLY + and − are not joined.
5. Give it power from USB first, without the lithium cell and with nothing on the terminals. Load the program. Take USB off.
6. Solder the clamp board on (below). Cut all soldered pins under the main board to 2 mm or less. Lay the board on the case's four posts and hold it with four **M2 × 5 mm** screws. Longer ones can come through the floor.
7. Check the pack's polarity with a meter, and plug it in.

The computer found no part of the board in the way in the case. The heights of the radio board's socket (8.5 mm) and pins are our estimates, and leave little room under the lid, so measure a kit before you order boards.

### Clamp board

The main board can measure one clamp. This small board (14 × 30 mm) adds a converter for the second and third, and sits on the pins marked EXTENSION. Its files are in [`hardware/clamp-board`](hardware/clamp-board): order it with **2 layers**, 1.6 mm, lead-free finish.

Do this before the main board goes into the case.

1. Fit the small parts, and then the terminal.
2. Solder a 2 × 4 pin header to EXTENSION on the main board, long pins up. Cut its ends under the main board to 2 mm or less.
3. **Cut every pin under the clamp board to 1 mm or less.** Cover its whole underside with two layers of polyimide (Kapton) tape, and leave only the eight holes free. The permit circuit lies below it. A short there could hold the motor on.
4. Put the board on the eight pins, down on their plastic, with its terminal towards the PANEL terminal. It fits one way only: turned round, it hangs over the radio. Solder all eight and cut them short.
5. Check with a meter that 3V3 and GND are not joined, and that no pin of the clamp board touches the main board.
6. Support the board from below with a finger or a piece of foam when you tighten its screws. Only the eight pins hold it.

## Loading the firmware

> [!WARNING]
> Never connect the XIAO to a computer while wires are on the terminals SUPPLY or PANEL. For an update of a unit that is fitted, the electrician locks the isolator off, and undoes and insulates them. **Fit the antenna before you power the radio.**

1. In the Arduino IDE's Preferences, add this board address: `https://files.seeedstudio.com/arduino/package_seeeduino_boards_index.json`
2. In Boards Manager, install **Seeed nRF52 Boards**. In Library Manager, install **RadioLib 8.0.0**.
3. Open `firmware/motor_starter_three_phase`, choose **Seeed XIAO nRF52840**, and upload. If the port does not appear, press the reset button twice quickly.
4. Open the Serial Monitor with line ending "New Line" and type `key`. It shows the unit's number and its own secret key. Write both down and keep the key to yourself: **whoever has it can start the motor.**

You don't change `LINK_KEY` for this product. It isn't used.

## Putting it together

Finish all the soldering before the LiPo cell goes in, and **never cut or solder on the board while the pack is plugged in.**

1. Glue the spring half of the contacts into the case's tower, with its wires led out through the opening, and crimp the BATTERY plug on.
2. Keep the four wall screw holes free: two are beside the board, and two are under the pack. Lay the antenna flat along a side wall.
3. Wire the pack: first OUT+ and OUT− to the flat half of the contacts, and the cell last, red to B+ and black to B−. Keep the cell's bare wires apart all the time, do not solder onto the cell itself, and if its plug has to go, change **one wire at a time**.
4. **Before you glue the pack's contacts, check with a meter that plus meets plus, and that the magnets attract.** Let this half find its place on the other one, and then glue it. Screw on the pack's cover.

## Testing it on the table

**Do this before any electrician comes.** You need the 24 V supply, two 24 V relays as K1 and K2, and four switches from 24 to R, M, T and V. Feed all four switches by **one** wire from 24, because one test takes it out. Join A, 2 and 3 to B, which stands for three clamps without current. No mains. Add the unit to the receiver first, as in [Setting it up](#setting-it-up).

"Drop K1" means within about a second, because the permit circuit empties slowly on purpose. **Two rules, or the tests prove nothing.** Press Start only when the rest is over, a minute after the last stop: before that, every unit refuses. And read the reason on the page: a locked unit says "It was stopped at the motor, or its protection tripped", and nothing else counts as a lock.

**Whenever K1 drops, open M within a second,** as a contactor would. Otherwise the unit asks for a turn of the selector (R open for 2 seconds) before the next start.

| Do this | It should |
|---|---|
| Close R, T and V, and open M. Press the XIAO's reset button, wait until the page hears the unit, and press Start within the first minute | refuse: the motor has to rest for a minute after the unit starts |
| Press Start after a minute | pull K1, then K2 for under a second. If you don't close M within 5 seconds, K1 lets go, the page shows `not_obeyed`, and it refuses a new start until you have opened R for 2 seconds |
| Start again, close M, press Stop, but leave M closed for 10 seconds. Then open it | drop K1, show `not_obeyed` after 5 seconds, and refuse a start after the rest until you have opened R for 2 seconds |
| Start again after the rest, and close M | keep K1 and report `running` |
| Press Stop | drop K1. Open M |
| While it runs, open R or V, one at a time | drop K1 each time and stay off when you close it again. V shows as `supply_fault` |
| Put V, T and M on one common wire to 24, and open that while it runs | drop K1 and show `supply_fault`, not `tripped`. Open M's switch, and join the common wire again, so that V and T close together. After the rest, the page can start again |
| Take the bridge off terminal 2 while it runs | show `sensor_fault`, and keep K1 on. Do the same with 3 and with A |
| With the bridges in place of clamps 2 and 3, put clamp 1 on A and B, round one wire of a certified 230 V appliance of at least 500 W that is not opened or changed (use a bought line splitter), and run it while K1 is on | show its amperes in `phase_1`, drop K1 within about 4 seconds with `supply_fault`. **Switch the appliance off and open M.** After the rest, refuse a start until you have opened R for 3 seconds |
| Do the same with the clamp on 2 and B, and on 3 and B. The two other inputs keep their bridges to B | show the amperes in `phase_2` and in `phase_3` |
| While it runs, open M **and leave it open** (the red button). In a second run, open T and right after it M (a trip) | drop K1, and refuse a start after the rest until you have closed T again and then opened R for 2 seconds |
| Lock it like that again. With M open, take out the one wire that feeds the four switches for 5 seconds, and put it back (a loose 24 V wire) | still refuse a start until you have opened R alone for 2 seconds |
| While it runs, pull the 24 V | drop K1, and report `mains_on` = 0 from the battery |
| While it runs, switch the receiver off | drop K1 after 15 minutes. Set `link_loss_min` to 3 for this test, and back again |
| While it runs, press the XIAO's reset button | drop K1 within about a second, and stay off |

**If any of these fails, do not connect it to a motor.**

## Fitting it

**Choose the place first.** A dry indoor wall within 10 m of the starter, below 40 °C and out of the sun, because of the lithium cell. Not inside a metal cabinet, because no radio gets out. In a pump house with spray, put it in a bigger plastic box with a gasket.

1. The electrician opens the isolator, locks it and proves the starter dead. In a pump's box, the capacitors are discharged too.
2. Screw the case to the wall with **all four** screws, cables downward. Lay both cables in their grooves, and screw a cable bar down on each until it can't be pulled through. The clamps' thin lead comes in through the small hole between them. A cable tie through the tunnel under it holds it.
3. The electrician builds the panel as in the diagram, and sets F1 to the motor's nameplate current. Keep the 24 V wires apart from the mains wires, in their own sleeve or duct. **Earth the motor and the panel.**
4. Check with the relays' and the contacts' data sheets that mains and 24 V have protective separation inside each. Put one clamp round **each** of the three insulated wires to the motor, after the overload relay. Never round a whole cable. Each has to click shut.
5. Put the warning sign on the motor and the starter.
6. **Take the motor's wires off F1 and insulate their ends.** Then switch on. The panel is live now, so this is for the electrician alone. If the page shows `supply_fault` and nothing pulls, PH may see the wrong phase order, which is as likely as the right one in a new panel. **Never bridge PH.** Isolate, lock, prove dead, and swap two wires on the **outgoing** side of the isolator. That turns the order for PH and the motor together. Then try the control circuit on Local, Off and Remote: green, red, overload relay's test button, emergency stop, start and stop from the page. Green must do nothing on Off, and nothing on Remote while the page has not started the motor. Turning to Off has to open the contactor. On Local it has to stay open after the power was away, **and after you press red and let go, until green is pressed.** **Before each of these tests the contactor has to be in.** On Remote, after the red button, the emergency stop or the overload relay, wait 3 seconds, turn the selector to Off for 2 seconds and back, and wait for the rest before you start again. **The last test needs a bridge from R to 24. Isolate, lock and prove dead before you put it in, and again before you take it out. It goes into the unit's own terminal PANEL, never into the panel: the contacts numbered 24 there carry mains.** With the selector on Local and the rest over, press Start on the page: K1 and K2 pull, K2 lets go within a second and K1 after about 5, and the contactor must not pull. If the relays don't pull, the test doesn't count. Take the bridge out.
7. **Test PH, still without the motor.** With the isolator off and locked, swap two of the wires that go to PH. Switch on: the contactor must not pull on Local or on Remote, and the page shows `supply_fault`. Switch off, lock, prove dead, and put the wires back. Then take one of PH's wires off, **insulate its end, which can be live**, and do the same. **Isolate, lock and prove dead, and put it back.**
8. **Check the direction.** Still isolated, locked and proved dead, connect the motor. The electrician starts it for a moment on Local. If it turns the wrong way, **isolate, lock and prove dead again**, and swap two of the motor's wires **behind the contactor**, never the wires of PH. A submersible pump that turns backwards gives little water, so compare the flow and the pressure.
9. On Remote with the motor running, try the red button, the emergency stop and the overload relay's test button, one after the other. Each has to stop it, and it has to stay off when you let go. **After each one,** set the button or the relay back, wait 3 seconds, turn the selector to Off for 2 seconds and back to Remote, and start again from the page after the rest: on a motor that is already off, the next test proves nothing. After the overload relay's test button the page has to show **`tripped`**.
10. **Test each clamp, also after every later work on the clamps or the motor's wires.** Isolate, lock and prove dead, and follow the three wires from F1 with the eye: one clamp on each, never two on one. Then isolate, lock and prove dead, take one clamp off its wire, close it empty, and start on Remote. The motor has to stop within about 4 seconds, with `supply_fault`. Isolate again, put it back, switch on, wait until the page hears the unit, turn the selector to Off for 3 seconds and back, and do the next one. Keep to the rest between starts.
11. Look at `phase_1`, `phase_2` and `phase_3`. They should be close together and near the nameplate current. If one is 10 % or more away from their average, ask the electrician to find out why.

**Every three months:** repeat steps 6 to 10. Step 8 comes before the motor runs, because its wires were off, and PH doesn't see them swapped. If PH was good before and is not now, look for its own wires first, and don't swap the main wires. Then stop the motor by the page, **isolate, lock and prove dead**, pull K1 and K2 out of their sockets, and measure their contacts 11-14 and 21-24 with a meter. All have to be open.

**Everybody who uses it should know:** to stop it for good, hold the red button for 2 seconds and turn the selector to Off. When you change from Remote to Local, wait a moment on Off, so that the contactor lets go.

## Setting it up

1. Open the [receiver's](https://github.com/boodskap/lora-receiver) page. Under **Add a motor unit**, enter the unit's number and key. Do that at the receiver, and not over a network you share with others.
2. Give it a name that nobody can mistake, such as "Borewell pump, north field".
3. Fill in the settings. The motor's maker says how often it may start and how long it has to rest.

| Name | First value | Meaning |
|---|---|---|
| `period_s` | 60 | Time between reports. A change is told at once |
| `rest_s` | 60 | Least rest between a stop and the next start, in seconds. Submersible pumps often need several minutes |
| `most_starts` | 50 | Most starts in 24 hours |
| `link_loss_min` | 15 | Off after this many minutes without the receiver. **At least 3 times `period_s`**, or it stops by itself with the receiver there. 0 keeps it running: only for a motor that does no harm when it runs on |
| `proof_s` | 5 | The contactor has to follow within this time |
| `max_run_min` | 60 | The longest run, in minutes |
| `normal_ma` | 0 | The motor's usual current in mA: the highest of `phase_1` to `phase_3`, times 1000, while it works properly. 0 switches the check for running dry off |
| `dry_percent` | 60 | Below this share of `normal_ma` for 10 seconds, it takes the pump for dry and stops it |

> [!CAUTION]
> **Orders from Boodskap and automatic rules start a motor that nobody is looking at.** Put the warning sign up first. Anybody who can use your Board can start the motor, so be careful whom you invite. A tank that is filled by a rule needs an overflow. Use a `LINK_KEY` of your own in the receiver and the tank's sensor before you set a rule. The stop on a Board works only if you allowed it, and only while the internet does.

### What it reports

| Name | Meaning |
|---|---|
| `running` | the contactor is in, or a clamp sees more than about 1 A although the contact says off. After a stop it turns to 0 only when that current is gone too. **Missing while `mains_on` is 0**, or while the 24 V wire to the contacts is loose, because the unit can't see the contactor without its 24 V |
| `remote_allowed` | the selector is on Remote. Also missing while `mains_on` is 0 |
| `tripped` | the overload relay has tripped. A pressed emergency stop shows as `running` = 0 only |
| `supply_fault` | the phase relay finds a phase missing or in the wrong order, or there is no control voltage (look at its fuse), or the clamps found one phase far below the others. What the clamps found stays on until the selector was turned away from Remote and back. **Have an electrician look before you start again** |
| `not_obeyed` | the motor did not start or stop as told. It stays on until somebody has been there: after a stop that failed, until the selector was turned away from Remote and back, and after a start that failed, until the next start that is accepted. **Send an electrician** |
| `running_dry` | stopped because the current was far too low |
| `refused` | why the last start was refused, as a [number](https://github.com/boodskap/lora-receiver/blob/main/protocol/PROTOCOL.md#orders-to-motor-units) |
| `sensor_fault` | the unit can't read its inputs, or a clamp is not connected or broken |
| `phase_1`, `phase_2`, `phase_3` | amperes in the three wires to the motor |
| `mains_on` | the unit's 24 V supply is there |

**`running` = 0 does not mean that the motor is safe to touch.**

With a LoRaWAN gateway the unit can report, but it takes no orders there. The change to it restarts the unit, so a running motor stops. Use the home receiver. [`lorawan/payload_formatter.js`](lorawan/payload_formatter.js) is for the reports.

## Its battery

It is there to report a power cut. With the supply connected, the XIAO keeps a full pack full, but charges with only about 50 mA. **To charge it the first time,** press the button at the pack's end, lift that end out, and plug a USB-C charger into the pack. It takes two to three hours. The unit listens all the time, so without its supply a full pack lasts a week or so by our estimate, not months.

> [!WARNING]
> - Charge where you can see it, on a hard surface, at room temperature. The charger gets warm, so keep its slots open.
> - Do not carry a loose pack with keys or coins. Its contacts are live.
> - Do not use a swollen, dented or unprotected cell. A cell that is kept full for years in a warm room can swell, so look at it once a year.
> - Some of these charger boards do not charge from a USB-C to USB-C cable. A USB-A to USB-C cable works.

## Limits and cautions

- **The unit protects nothing by itself.** Overload relay, fuses or breaker, earth connection, earth-leakage protection and phase relay do their work without it. The comparison of the three currents, the check for running dry and the time limits are extras.
- **Far above 30 A the clamps are not exact.** They should still show which phase has no current. That is worked out and tried in the computer tests up to 100 A, but not with real clamps.
- **A small unbalance is not noticed.** Only a phase below 60 % of the highest one stops the motor. A supply that is a little uneven all the time heats a motor too, so look at the three currents now and then.
- **With a condenser or another load behind the clamps,** their currents are not the motor's. Put the clamps on the motor's own wires.
- **The stop order needs radio.** The receiver repeats it for a minute. If there is no answer, go there.
- **A motor that is started by hand on Local** runs without any of the unit's limits.
- **The rest time, the count of starts and the memory of the red button** begin again after the unit itself restarts, for example without its battery.
- `RESET_AT_MOTOR` in [`config.h`](firmware/motor_starter_three_phase/config.h) keeps the page from starting after the red button, a trip, or a start or stop that was not obeyed. Leave it on. After a phase that the clamps found missing, the selector is always needed.
- **Privacy.** Orders and reports are signed, so they can't be forged without the key, but they are not encrypted.
- **Radio rules.** The home link uses 865.4 MHz, in India's licence-exempt 865 to 868 MHz band. Other countries have other rules.

## Packaging

![The open box from above, with the motor control unit and its parts in their thermocol pockets](docs/images/packaging_open.png)

A snug cardboard box, 255 x 180 x 110 mm inside, with pockets cut from flat thermocol (EPS) sheets. [`packaging`](packaging) has the cutting files, full-size paper patterns and a packing guide, with notes on sending the battery. It is a design: nothing has been cut or drop-tested yet.

## To make this a product

This is a proof of concept. A company that takes it further should at least do this:

**Test what is only calculated**
- Hold and release times of the permit circuit at 0 to 60 °C, with every single part opened and shorted, one at a time.
- Thousands of starts with real contactors, relays and motors from 1 to 7.5 HP, and radio range beside running motors and drives.
- Lost and swapped phases at light and full load, before and behind the contactor, with several makes of phase relay. A turning motor feeds the lost phase.
- Surges, bursts and induced voltage on 10 m of panel cable, and swapped or shorted wires at every terminal.
- Heat in the closed case, and pull on the cables with a scale after weeks at 40 °C.

**Improve**
- Two permit relays with forced-guided contacts that are checked against each other before each start.
- One main board that takes three clamps, without a second board on pins.
- One certified radio module on the board, signed updates by radio, and keys in a secure element.
- A DIN rail housing with an outside antenna, plug-in terminals, and a supply on board from a certified module.
- A record of who started what, and a second confirmation for starts from far away.

**Ask a test lab about**
- A risk assessment for the machine (ISO 12100) and its control circuit (IEC 60204-1). Whether a remote start is allowed at all depends on the machine.
- The panel as a whole: IEC 61439, and motor starters: IEC 60947-4-1.
- Control gear and electronic equipment: IEC 60947-5-1, IEC 62368-1 or IEC 61010-1, and electromagnetic compatibility for industry (IEC 61000-6-2 and -6-4).
- India's quality control orders for switchgear and machinery, which have changed several times. Ask BIS for today's state.
- The lithium cell: IEC 62133-2, with BIS registration in India, and UN 38.3 for transport.
- Equipment type approval of the radio by India's WPC, and the rules of every other country of sale.

This list comes from general knowledge of such products. It is a start for that talk, and not a statement of which rules apply.

## In this repository

| Folder | What is in it |
|---|---|
| [`firmware/motor_starter_three_phase`](firmware/motor_starter_three_phase) | The program. `motor_logic.h` decides when the motor may run, `phase_watch.h` compares the three currents, `panel.h` and `clamp_board.h` read the boards. `sensor_node.h`, `sensor_link.h`, `order_node.h`, `order_link.h` and `own_key.h` are shared and come from the [receiver's repository](https://github.com/boodskap/lora-receiver) |
| [`lorawan`](lorawan) | Payload formatter for The Things Stack and ChirpStack |
| [`hardware`](hardware) | STL, 3MF and STEP files, the source of the 3D model in `source`, the main circuit board in `pcb` and the clamp board in `clamp-board` |
| [`docs`](docs) | Wiring diagram and pictures |
| [`tests`](tests) | Checks that need no hardware: `tests/run.sh` |
| [`packaging`](packaging) | Cardboard box and thermocol insert: cutting files, paper patterns and the packing guide |

## License

[MIT](LICENSE). The program uses [RadioLib](https://github.com/jgromes/RadioLib), which has an MIT license too.
