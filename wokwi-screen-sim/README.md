# PGPEMU Wokwi screen simulator

This is a Wokwi-ready display preview that uses the documented `board-ssd1306` part.

It cycles through the same high-level states the firmware emits:
- Boot
- Advertising
- Pokemon in range
- Pokestop in range
- Caught / fled
- Bag full / balls empty / box full
- Items received

How to use it:
1. Open the Wokwi ESP32 template in the browser.
2. Replace the default files with this project.
3. Start the simulation.

Wokwi does not simulate Bluetooth, so this project is focused only on the screen preview.