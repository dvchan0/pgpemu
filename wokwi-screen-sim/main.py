from machine import Pin, I2C
import ssd1306
import time


i2c = I2C(0, scl=Pin(22), sda=Pin(21))
oled = ssd1306.SSD1306_I2C(128, 64, i2c)

SCENES = [
    ("Booting PGPEMU", "Device startup screen.", ["YellowPGP", "Ready in 3s", "UART menu live"]),
    ("Advertising", "Waiting for a phone.", ["Bluetooth: on", "Connections: 0/4", "Ready to pair"]),
    ("Pokemon in range", "Autocatch armed.", ["Action: press", "Color: green", "Delay: random"]),
    ("Pokestop in range", "Autospin armed.", ["Action: press", "Color: blue", "Delay: random"]),
    ("Pokemon caught", "Success animation.", ["Result: caught", "Shakes: 3", "Flash: green"]),
    ("Pokemon fled", "Failure animation.", ["Result: fled", "Shakes: 3", "Flash: pink"]),
    ("Bag is full", "Spin blocked.", ["Result: error", "Color: white", "Action: alert"]),
    ("Pokeballs empty", "Catch blocked.", ["Result: error", "Color: red", "Action: alert"]),
    ("Box full", "Catch blocked.", ["Result: error", "Color: red", "Action: alert"]),
    ("Got items", "Pokestop rewards.", ["Result: items", "Color: blue", "Action: done"]),
]


def draw_scene(title, subtitle, rows):
    oled.fill(0)
    oled.text("PGPEMU", 0, 0)
    oled.hline(0, 10, 128, 1)
    oled.text(title[:16], 0, 16)
    oled.text(subtitle[:16], 0, 28)
    y = 40
    for row in rows[:3]:
        oled.text(row[:16], 0, y)
        y += 10
    oled.show()


while True:
    for title, subtitle, rows in SCENES:
        draw_scene(title, subtitle, rows)
        time.sleep(2)