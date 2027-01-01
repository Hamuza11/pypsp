from pypsp import *

app = PSPApp("Star Catcher")
screen = Screen()
pad = Controller()
catch_sound = Audio.load("assets/catch.wav")

player_x = 216
objects = []
score = 0
lives = 3
spawn_in = 0.5
seed = 12345
game_over = False

while app.running:
    delta = app.clock.tick()
    if delta > 0.1:
        delta = 0.1
    if pad.pressed(Button.START):
        app.stop()

    if game_over:
        if pad.pressed(Button.CROSS):
            player_x = 216
            objects = []
            score = 0
            lives = 3
            spawn_in = 0.5
            game_over = False
    else:
        axis_x = pad.analog()[0]
        if pad.held(Button.LEFT):
            axis_x -= 1.0
        if pad.held(Button.RIGHT):
            axis_x += 1.0
        player_x += axis_x * 190 * delta
        if player_x < 0:
            player_x = 0
        if player_x > 432:
            player_x = 432

        spawn_in -= delta
        if spawn_in <= 0:
            seed = (seed * 1103515245 + 12345) & 0x7fffffff
            objects.append([20 + (seed % 420), -16, 70 + (seed % 50)])
            spawn_in = 0.65

        remaining = []
        for obj in objects:
            obj[1] += obj[2] * delta
            if (obj[1] >= 228 and obj[1] <= 250 and
                    obj[0] + 12 >= player_x and obj[0] <= player_x + 48):
                score += 1
                catch_sound.play()
            elif obj[1] > 272:
                lives -= 1
            else:
                remaining.append(obj)
        objects = remaining
        if lives <= 0:
            game_over = True

    screen.clear(Color.BLACK)
    if not game_over:
        for obj in objects:
            screen.fill_rect(int(obj[0]), int(obj[1]), 12, 12, Color.MAGENTA)
    screen.fill_rect(int(player_x), 240, 48, 8, Color.CYAN)
    screen.text("Score %d  Lives %d" % (score, lives), 16, 12, Color.WHITE)
    if game_over:
        screen.text("Game over", 168, 110, Color.YELLOW, 2)
        screen.text("CROSS to retry", 120, 145, Color.YELLOW)
    else:
        screen.text("Catch the stars!", 16, 42, Color.CYAN)
    screen.present()
catch_sound.stop()
