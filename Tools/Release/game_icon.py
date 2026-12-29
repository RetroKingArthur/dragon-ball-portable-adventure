"""The icon of the game's program: a steep mountain before the sun, drawn here in large pixels"""
CELLS = 32  # in each direction
SKY, SUN, ROCK, SHADOW, GRASS = (92, 182, 217), (255, 243, 196), (79, 154, 148), (31, 107, 94), (89, 160, 79)


def _half_width(y):
    """Of the mountain, which begins at the eighth row"""
    return min(8, round(((y - 7) * 7) ** 0.5)) + (y - 8) // 6


def _colour(x, y):
    if y >= 28:
        return SHADOW
    side = x - 14
    if y >= 8 and -_half_width(y) <= side < _half_width(y):
        if y < 13 + (x * 7 % 4):
            return GRASS
        return SHADOW if side > 1 + (y % 5) // 3 else ROCK
    return SUN if (x - 23) ** 2 + (y - 8) ** 2 <= 17 else SKY


def pixel(x, y):
    x, y = x // 8, y // 8
    inside = min(x, CELLS - 1 - x) + min(y, CELLS - 1 - y) >= 5 and 2 <= x < 30 and 2 <= y < 30
    corner = min(x - 2, 29 - x) + min(y - 2, 29 - y)
    return bytes((*_colour(x, y), 255)) if inside and corner >= 3 else bytes(4)
