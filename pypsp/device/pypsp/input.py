import _pypsp


class Button:
    SELECT = 0x000001
    L3 = 0x000002
    R3 = 0x000004
    START = 0x000008
    UP = 0x000010
    RIGHT = 0x000020
    DOWN = 0x000040
    LEFT = 0x000080
    LTRIGGER = 0x000100
    RTRIGGER = 0x000200
    L2 = LTRIGGER
    R2 = RTRIGGER
    L1 = 0x000400
    R1 = 0x000800
    TRIANGLE = 0x001000
    CIRCLE = 0x002000
    CROSS = 0x004000
    SQUARE = 0x008000
    HOME = 0x010000
    HOLD = 0x020000


class Controller:
    def update(self):
        # Screen.present also polls once per frame.  This method is useful for
        # custom loops that do not present a frame.
        _pypsp.pad_update()

    def pressed(self, button):
        return _pypsp.pad_pressed(button)

    def released(self, button):
        return _pypsp.pad_released(button)

    def held(self, button):
        return _pypsp.pad_held(button)

    def analog(self):
        return _pypsp.pad_analog()

    @property
    def analog_x(self):
        return self.analog()[0]

    @property
    def analog_y(self):
        return self.analog()[1]
