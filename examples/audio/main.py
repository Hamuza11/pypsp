from pypsp import *

app = PSPApp("Audio Test")
screen = Screen()
pad = Controller()
music = Audio.load("assets/music.wav")
music.play()

while app.running:
    app.clock.tick()
    screen.clear(Color.BLACK)
    if pad.pressed(Button.START):
        app.stop()
    if pad.pressed(Button.CROSS):
        if music.playing():
            music.stop()
        else:
            music.play()
    screen.text("PCM audio playback", 24, 30, Color.WHITE, 2)
    screen.text("CROSS: play / stop", 24, 80, Color.CYAN)
    screen.text("START: quit", 24, 110, Color.YELLOW)
    screen.present()
music.stop()
