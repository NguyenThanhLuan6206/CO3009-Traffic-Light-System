# CO3009 - Two-Road Traffic Light System

## 1. Project Description
This is an intersection traffic light system project utilizing the STM32F103RB microcontroller on the XNUCLEO-F103RB board. The system integrates an $O(1)$ scheduler and includes the following main features:
* **Automatic mode:** The Red - Green - Amber lights of the two roads cycle alternately according to configured durations.
* **Manual mode:** The user changes the light states using push buttons.
* **Tuning mode:** The durations of the Red - Green - Amber lights are adjusted using push buttons, with configuration info displayed on the LCD.
* **Environment display:** Reads the DHT20 sensor and shows the current temperature and humidity on the LCD.

**Team Members:**
* Nguyen Thanh Luan (Student ID: 2452711)
* Doan Anh Kiet (Student ID: )

## 2. Folder Structure
* `Traffic_light/Core/Inc/`: Contains shared header files and modules (`global.h`, `scheduler.h`, `software_timer.h`, `button.h`, `traffic_light.h`, `dht20.h`, `lcd.h`, `fsm.h`).
* `Traffic_light/Core/Src/`: Contains the corresponding `.c` source files that implement the logic (`main.c`, `scheduler.c`, `software_timer.c`, `button.c`, `traffic_light.c`, `dht20.c`, `lcd.c`, `fsm.c`).

## 3. Build and Flashing Instructions
1. Clone the repository to your local machine.
2. Open STM32CubeIDE and import the project from the cloned folder. Ensure the project target is configured for the **NUCLEO-F103RB** board and the Debug setting is set to **Serial Wire**.
3. Click **Build**.
4. Connect the board to your computer and click **Run** to flash the program.

## 4. How to Operate
* **Automatic Mode (`AUTO`):**
  * Starts automatically after power-on/reset (`SYS_INIT` → `AUTO_INIT`), cycling through `AUTO_RED1_GREEN2` → `AUTO_RED1_AMBER2` → `AUTO_GREEN1_RED2` → `AUTO_AMBER1_RED2`.
  * The 16×2 LCD displays the countdown timers of Road 1 and Road 2 on Row 1 (`R1:xxs | R2:xxs`) and the DHT20 temperature and humidity on Row 2 (`T:xxC  | H:xx%`).
  * **Button 1 (`D7`):** Switches from Automatic Mode to Manual Mode (`MAN_INIT`).
* **Manual Mode (`MANUAL`):**
  * **Button 2 (`D8`):** Cycles manually through `MAN_RED1_GREEN2` → `MAN_RED1_AMBER2` → `MAN_GREEN1_RED2` → `MAN_AMBER1_RED2` → `MAN_RED1_GREEN2` (or returns from `MAN_ALL_RED` to `MAN_RED1_GREEN2`).
  * **Button 3 (`D9`):** Switches both roads to Red (`MAN_ALL_RED`).
  * **Button 1 (`D7`):** Switches from Manual Mode to Tuning Mode (`TUN_INIT`).
* **Tuning Mode (`TUNING`):**
  * Adjusts durations in sequence: `TUN_RED` (`[1..99]`s) → `TUN_AMBER` (`[1..9]`s) → `TUN_GREEN` (`[1..99]`s).
  * **Button 2 (`D8`):** Click to increase by 1s, or hold for `0.5s` to increase continuously (clamped at max).
  * **Button 3 (`D9`):** Click to decrease by 1s, or hold for `0.5s` to decrease continuously (clamped at `1`s).
  * **Button 4 (`D10`):** Click to save (`RED_SAVE` / `AMBER_SAVE` / `GREEN_SAVE`) and advance to the next stage.
  * **Button 1 (`D7`):** Click to skip saving the current light and advance to the next stage.
  * After `TUN_GREEN`, the system runs `TUN_AUTO_BALANCE` (enforcing `Red = Amber + Green`) and `TUN_VALIDATION` (displaying `VALID` or `INVALID` on the LCD for `1.5s` before returning to `AUTO_INIT`).
* **System Reset (`USER_BUTTON` on `PC13`):**
  * Pressing and holding the on-board `USER` button (`PC13`) in any mode transitions the system to `SYS_INIT` and holds **both roads at RED** (`R1:RED | R2:RED`) for as long as the button is held.
  * Releasing `PC13` resets the durations to their default values (`Red = 5s`, `Amber = 2s`, `Green = 3s`) and starts Automatic Mode (`AUTO_INIT`).