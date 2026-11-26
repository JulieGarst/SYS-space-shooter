# Space Shooter on Raspberry Pi

A retro space shooter on a Raspberry Pi 4b with an OLED display and GPIO buttons.
Group exercise in *Systems Programming* at Aarhus University.

Each part of the game (buttons, ship, bullets, enemies, display) runs in its own thread.
We implemented the button and bullet handling and made the threads work safely together
using **mutexes and condition variables**.

**Tech:** C++ · threads · mutexes & condition variables · Linux GPIO · I2C · CMake
