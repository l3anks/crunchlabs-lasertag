# CrunchLabs Laser Tag - Custom Level 3 Build (Gunnar)

A highly customized firmware for the CrunchLabs Laser Tag kit, featuring enhanced gameplay mechanics including an LED ammo counter, reload system, player lives, and haptic feedback.

## 🚀 Features

* **LED Ammo Display:** Uses a 6-LED NeoPixel strip to show your remaining shots in bright green.
* **Hold-to-Reload:** Hold the trigger button for 1.5 seconds to instantly reload all 6 shots.
* **5-Life System:** Each player starts with 5 lives. 
* **Haptic & Visual Hit Feedback:** When you get hit:
  * Your goggles automatically close to blind you for 8 seconds.
  * The vibration motor pulses. The rumble pattern intensifies as you lose more lives.
* **Game Over State:** When you lose all 5 lives, your goggles will permanently close, indicating you are eliminated. The board must be rebooted to play again.
* **Team Selection:** Hardware jumper support to select between 3 different teams to prevent friendly fire.

## 🛠️ Hardware Requirements

* 1x Arduino (compatible with CrunchLabs kit)
* 1x IR Transmitter LED
* 1x IR Receiver Module
* 1x Micro Servo (for goggles)
* 1x Arcade Button (Trigger)
* 1x 6-LED WS2812B NeoPixel Strip
* 1x 3V Vibration Motor
* 1x NPN Transistor (e.g., PN2222)
* 1x Resistor (for transistor base)

## ⚡ Pinout & Wiring

| Component | Arduino Pin | Notes |
| :--- | :--- | :--- |
| **IR Transmitter** | `D3` | Sends the IR beam. |
| **IR Receiver** | `D5` | Receives incoming IR beams. |
| **Servo Motor** | `D9` | Controls the goggles visor. |
| **Trigger Button** | `D12` | Connects to D12 and GND. |
| **NeoPixel Strip** | `D11` | Data pin for the 6-LED ammo strip. |
| **Vibration Motor** | `D10` | *Must be driven via an NPN Transistor!* (See diagram below) |
| **Team 1 Jumper** | `A1` (Pin 15) | Connect to GND to select Team 1. |
| **Team 2 Jumper** | `A2` (Pin 16) | Connect to GND to select Team 2. |
| **Team 3 Jumper** | `A3` (Pin 17) | Connect to GND to select Team 3. |

### Vibration Motor Wiring (CRITICAL)
Do not connect the motor directly to the Arduino pins. Use an NPN Transistor as a switch:
1. **Red Motor Wire:** Connect to **3V**.
2. **Blue Motor Wire:** Connect to the **Right Leg (Collector)** of the transistor.
3. **Pin 10:** Connect a resistor from D10 to the **Middle Leg (Base)** of the transistor.
4. **GND:** Connect the **Left Leg (Emitter)** to Arduino **GND**.

*(Orientation assumes the flat side of a standard TO-92 NPN transistor is facing you).*

## 🎮 How to Play

1. **Power On:** Turn on the board. The goggles will calibrate and open, and all 6 ammo LEDs will light up green.
2. **Shoot:** Press the trigger to fire. One ammo LED will turn off per shot. There is a 500ms cooldown between shots.
3. **Reload:** When out of ammo, hold the trigger button for 1.5 seconds. All LEDs will light up indicating a full magazine.
4. **Getting Hit:** If struck by an enemy beam, your goggles will drop for 8 seconds and your gun will vibrate. You cannot be hit again while your goggles are down.
5. **Elimination:** After taking 5 hits, your goggles will stay closed forever. Cycle the power on the Arduino to restart!

## ⚙️ Libraries Required

Before compiling in the Arduino IDE, ensure you have installed the following libraries via the Library Manager:
* `IRremote` by shirriff
* `Adafruit NeoPixel` by Adafruit
* `Servo` (Standard Arduino Library)

## 📄 License
MIT License - Based on original code by Crunchlabs LLC.
