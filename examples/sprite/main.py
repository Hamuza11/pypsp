from pypsp import *

app = PSPApp("Sprite Movement")
screen = Screen()
pad = Controller()
player = Sprite("assets/player.png", x=100, y=100)

while app.running:
    delta = app.clock.tick()
    if delta > 0.1:
        delta = 0.1
    screen.clear(Color.BLACK)
    if pad.pressed(Button.START):
        app.stop()
    axis_x, axis_y = pad.analog()
    if pad.held(Button.LEFT):
        axis_x -= 1.0
    if pad.held(Button.RIGHT):
        axis_x += 1.0
    if pad.held(Button.UP):
        axis_y -= 1.0
    if pad.held(Button.DOWN):
        axis_y += 1.0
    player.x += axis_x * 140 * delta
    player.y += axis_y * 140 * delta
    if player.x < 0:
        player.x = 0
    if player.y < 0:
        player.y = 0
    if player.x > 456:
        player.x = 456
    if player.y > 240:
        player.y = 240
    player.draw(screen)
    screen.text("D-pad or analog to move; START quits", 12, 12, Color.WHITE)
    screen.present()
