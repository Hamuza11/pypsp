from pypsp import *

app = PSPApp("Sprite Animation")
screen = Screen()
pad = Controller()
animation = Animation([
    "assets/frame0.png", "assets/frame1.png",
    "assets/frame2.png", "assets/frame3.png",
], fps=6, x=216, y=110, scale=4)

while app.running:
    delta = app.clock.tick()
    animation.update(delta)
    screen.clear(Color.BLACK)
    if pad.pressed(Button.START):
        app.stop()
    animation.draw(screen)
    screen.text("Animated sprite - START quits", 20, 20, Color.WHITE)
    screen.present()
