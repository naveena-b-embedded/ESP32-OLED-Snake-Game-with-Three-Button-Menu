# ESP32 OLED Snake Game with Three-Button Menu

![MCU](https://img.shields.io/badge/MCU-ESP32-blue) ![Display](https://img.shields.io/badge/Display-SSD1306%20OLED%20128x64-orange) ![IDE](https://img.shields.io/badge/IDE-Arduino%20IDE-00979D) ![Protocol](https://img.shields.io/badge/Protocol-I2C-lightgrey) ![Language](https://img.shields.io/badge/Language-Arduino%20C%2B%2B-lightgrey)

## Project Overview

This project turns an **ESP32** and a **0.96" SSD1306 OLED (128x64)** into a small handheld game console. On boot, the OLED shows a menu with **Play Snake** and **About**. Three push buttons control everything: **A** and **B** move the menu highlight or turn the snake, and **C** selects or goes back.

The game is **Snake**. The snake moves across a 32x16 grid, eats food to grow, and ends the game if it runs into its own body. Walls wrap around, so leaving one edge brings the snake back on the opposite side. The best score for the session is kept as the high score.

The code is written in **Arduino C++** and uses the **Adafruit SSD1306** and **Adafruit GFX** libraries for display output. It shows how to combine I2C display drawing, button input with debouncing, and a simple state machine to manage screens.

This project covers four topics: I2C communication, GPIO input with internal pull-ups, software debouncing, and game-loop timing with `millis()`.

## Key Features

* Boot menu with highlighted selection
* Snake game on a 128x64 OLED (4 px cells, 32x16 grid)
* Wrap-around walls and growing snake body
* Random food placement
* Session high score
* Game-over screen with final score
* About screen with controls
* Three-button control with 150 ms software debounce
* Serial output of the score at 115200 baud
* No external resistors needed for the buttons (internal pull-ups)

## Working Principle

1. On power-up, `setup()` configures the three button pins as `INPUT_PULLUP`, starts I2C on GPIO21 (SDA) and GPIO22 (SCL), initializes the OLED, and draws the menu.
2. `loop()` runs a state machine with four states: `MENU`, `GAME`, `GAME_OVER` and `ABOUT`.
3. A button press is detected on the falling edge (HIGH to LOW). The debounce check ignores bounces within 150 ms.
4. In `GAME`, `updateGame()` moves the snake every 140 ms. It checks for self-collision, grows the snake if it ate food, and redraws the screen.
5. When the snake hits itself, `gameOver()` updates the high score, prints the score over Serial, and shows the Game Over screen.
6. Pressing any button on the Game Over screen returns to the menu.

| Screen    | Button A       | Button B       | Button C       |
| --------- | -------------- | -------------- | -------------- |
| Menu      | Move up        | Move down      | Select / open  |
| Game      | Turn left      | Turn right     | Quit to menu   |
| Game Over | Return to menu | Return to menu | Return to menu |
| About     | -              | -              | Back to menu   |

| Module            | Role                                                 |
| ----------------- | ---------------------------------------------------- |
| `buttonPressed()` | Edge detection and debounce for each button          |
| `loop()`          | State machine that routes input to the active screen |
| `updateGame()`    | Snake movement, collision, food, and scoring         |
| `drawMenu()`      | Menu layout and high score display                   |
| `gameOver()`      | High score update and Game Over screen               |

## Components Required

| Component             | Part              | Value         | Quantity  |
| --------------------- | ----------------- | ------------- | --------- |
| Microcontroller board | ESP32 DevKit (30-pin) | -         | 1         |
| Display               | SSD1306 OLED, I2C | 0.96", 128x64 | 1         |
| Push button           | Tactile switch    | -             | 3         |
| Breadboard            | -                 | -             | 1         |
| Jumper wires          | -                 | -             | As needed |
| USB cable             | USB data cable    | -             | 1         |

### Hardware Setup

![OLED Hardware Setup](Aboutpage_Snakegame.jpeg)

### Pin Connections

| Part        | Pin       | ESP32 Pin |
| ----------- | --------- | --------- |
| OLED        | VCC       | 3V3       |
| OLED        | GND       | GND       |
| OLED        | SDA       | GPIO21    |
| OLED        | SCL       | GPIO22    |
| Button A    | One leg   | GPIO25    |
| Button B    | One leg   | GPIO26    |
| Button C    | One leg   | GPIO27    |
| All buttons | Other leg | GND       |

* **OLED:** connect to the 3.3 V rail, not 5 V, unless your module has a regulator.
* **Buttons:** each button bridges its GPIO pin and GND. Use two legs on opposite corners of the button. No external resistors are needed because the pins use the internal pull-ups enabled in software.

## Source Code

The complete program is in the file `esp32_oled_snake.ino`. It contains the button handling, the screen state machine, the snake logic, and the display functions.

To change the game speed or the debounce time, edit these values:

```cpp
const unsigned long MOVE_MS = 140;   // snake speed in ms per move (lower = faster)
// in buttonPressed():
millis() - btnTime[i] > 150          // debounce time in ms
```

## Setup Process

### Step 1: Install the Arduino IDE and ESP32 Board Support

Install the **Arduino IDE**. Then open **File → Preferences**, add the ESP32 board manager URL, and install the **esp32 by Espressif Systems** package from **Tools → Board → Boards Manager**.

### Step 2: Install the Libraries

Open **Tools → Manage Libraries** and install:

* **Adafruit SSD1306**
* **Adafruit GFX Library**

### Step 3: Wire the Hardware

Connect the OLED and buttons as shown in the Pin Connections table.

### Step 4: Open and Upload the Sketch

Open `esp32_oled_snake.ino`. Select your board (for example, **ESP32 Dev Module**) and the correct COM port, then click **Upload**.

### Step 5: Open the Serial Monitor

Open **Tools → Serial Monitor** and set the baud rate to **115200**.

### Step 6: Play the Game

Power the board, select **Play Snake** with button C, and steer with A and B.

## Output

Serial Monitor after a game ends:

```
Game over. Score: <your score>
```

If the OLED is not detected:

```
OLED not found
```

![Gameplay Screen](Playgame_page.jpeg)

**Demo video:** [Watch the demo](https://drive.google.com/file/d/1T9HYj4ZhdC9Nk53ck2WW0SLEm4G6a8cx/view?usp=drivesdk)

## Important Notes

* **OLED address:** the code uses `0x3C`. Some modules use `0x3D`. If the screen stays blank, change `OLED_ADDR` and upload again, or run an I2C scanner.
* **Power:** the OLED must be powered from 3V3 (or 5 V only if the module has a regulator).
* **Buttons:** a wrong action, such as A turning right, usually means the wires on those two pins are swapped.
* **High score:** it is kept in RAM, so it resets when the board is powered off.
* **Pins:** GPIO25, GPIO26 and GPIO27 are used for buttons. Avoid strapping pins for buttons.

## Future Improvements

* Save the high score to flash (Preferences or EEPROM) so it survives power cycles
* Add speed levels that increase as the score grows
* Add a second game, such as Pong, to the menu
* Add a buzzer for eating and game-over sounds
* Show the score on the OLED during play
* Add Wi-Fi to upload scores to an online leaderboard
