from pypsp import *

app = PSPApp("Hello PSP")
screen = Screen()
pad = Controller()

while app.running:
    app.clock.tick()
    screen.clear(Color.BLACK)
    if pad.pressed(Button.START):
        app.stop()
    screen.text("Hello PSP!", 24, 24, Color.WHITE, 2)
    screen.text("MicroPython + PSPSDK", 24, 70, Color.CYAN)
    screen.text("Press START to quit", 24, 110, Color.YELLOW)
    screen.present()
