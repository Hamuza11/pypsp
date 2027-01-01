from pypsp import *

app = PSPApp("Controller Test")
screen = Screen()
pad = Controller()
buttons = [
    (Button.CROSS, "CROSS"), (Button.CIRCLE, "CIRCLE"),
    (Button.SQUARE, "SQUARE"), (Button.TRIANGLE, "TRIANGLE"),
    (Button.UP, "UP"), (Button.DOWN, "DOWN"),
    (Button.LEFT, "LEFT"), (Button.RIGHT, "RIGHT"),
    (Button.L1, "L1"), (Button.R1, "R1"),
    (Button.START, "START"), (Button.SELECT, "SELECT"),
]

while app.running:
    app.clock.tick()
    screen.clear(Color.BLACK)
    if pad.pressed(Button.START):
        app.stop()
    screen.text("Controller input", 20, 12, Color.WHITE, 2)
    row = 0
    column = 0
    for button, label in buttons:
        if pad.held(button):
            screen.text(label, 20 + column * 105, 55 + row * 30, Color.GREEN)
        row += 1
        if row == 6:
            row = 0
            column += 1
    axis_x, axis_y = pad.analog()
    screen.text("Analog: %.2f %.2f" % (axis_x, axis_y), 20, 250, Color.CYAN)
    screen.present()
