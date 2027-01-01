"""Paints a picture as a .webp photo: a large SVG file is slow to open, and GitHub does not show it at all."""
import functools
import io
import math
import os

from PIL import Image, ImageDraw, ImageFont

from shapes import Box, Dots, Ground, Text

QUALITY = 88  # of 100
FINER = 2  # A part is painted so many times as large, and then made small: so lines and letters have smooth edges
PART = 1024  # pixels. The photo of the world is large, so it is painted in parts
TEXT, TEXT_EDGE = '#ebebeb', '#202024'
EDGE_WIDTH = 0.1  # of the size of a letter, on each side
BOLD_WIDTH = 0.03
ANCHORS = {'start': 'ls', 'middle': 'ms', 'end': 'rs'}


@functools.lru_cache(maxsize=64)
def load_font(size):
    """The font of Pillow itself: so a photo looks the same on each computer."""
    return ImageFont.load_default(size)


def check_pillow():
    """Stops with a clear text when this Pillow cannot write letters. Better now than after all the work."""
    try:
        load_font(12).getbbox('A')
    except (TypeError, ImportError, OSError):
        raise SystemExit('This tool needs Pillow 10.1 or later, with FreeType. On Ubuntu and Debian: '
                         'sudo apt install python3-pil') from None


def paint_photo(picture, file, sharpness):
    """Writes the photo, with so many pixels for one of the SVG file."""
    scale = picture.pixels * sharpness
    size = tuple(round(side * scale) for side in picture.view[2:])
    photo = Image.new('RGB', size, picture.background)

    # The ground needs no smooth edges, and it is below everything else.
    lines = []
    for shape in picture.shapes:
        if isinstance(shape, (Box, Ground)):
            paint_ground(photo, shape, picture.view, scale)
        else:
            lines += make_strokes(shape, picture.view, scale, sharpness)
    for left in range(0, size[0], PART):
        for top in range(0, size[1], PART):
            paint_part(photo, lines, (left, top, min(left + PART, size[0]), min(top + PART, size[1])))
    os.makedirs(os.path.dirname(os.path.abspath(file)), exist_ok=True)
    photo.save(file, quality=QUALITY)


def paint_ground(photo, shape, view, scale):
    """A box, or an image of the land."""
    left, top = round((shape.x - view[0]) * scale), round((shape.y - view[1]) * scale)
    width, height = max(1, round(shape.width * scale)), max(1, round(shape.height * scale))
    if isinstance(shape, Box):
        ImageDraw.Draw(photo).rounded_rectangle((left, top, left + width, top + height), shape.round * scale,
                                                shape.color)
        return
    with Image.open(io.BytesIO(shape.webp)) as image:
        image = image.convert('RGBA').resize((width, height), Image.Resampling.BOX if width < image.width else
                                             Image.Resampling.BICUBIC)
    photo.paste(image, (left, top), image)


def paint_part(photo, strokes, part):
    """Everything on one part of the photo that is on top of the ground."""
    left, top, right, bottom = part
    seen = [paint for (low_x, low_y, high_x, high_y), paint in strokes
            if low_x < right and high_x > left and low_y < bottom and high_y > top]
    if not seen:
        return
    size = right - left, bottom - top
    # Each pixel becomes a square of the same colour: where nothing comes on top, the photo stays exactly as it was.
    image = photo.crop(part).resize((size[0] * FINER, size[1] * FINER), Image.Resampling.NEAREST)
    draw = ImageDraw.Draw(image)
    for paint in seen:
        paint(draw, left, top)
    photo.paste(image.reduce(FINER), (left, top))


# ---- From a shape to strokes: each one has the piece of the photo that it is on, and the function that paints it ----

def make_strokes(shape, view, scale, sharpness):
    """The strokes of one shape, in pixels of the photo."""
    def place_of(place):
        """A place in the photo."""
        return (place[0] - view[0]) * scale, (place[1] - view[1]) * scale

    if isinstance(shape, Text):
        yield make_text(shape, *place_of((shape.x, shape.y)), shape.size * scale)
        return

    style = shape.style
    unit = scale if style.is_legend else sharpness
    width, dash = style.width * unit, [length * unit for length in style.dash]
    if isinstance(shape, Dots):
        for place in shape.places:
            yield make_dot(*place_of(place), width, style.color)
        return
    for line in shape.lines:
        places = list(map(place_of, line))
        for piece in split_dashes(places, *dash) if dash else [places]:
            yield make_line(piece, width, style.color)


def make_dot(x, y, width, color):
    """A round dot."""
    half = width / 2

    def paint(draw, left, top):
        """Paints it on a part of the photo."""
        draw.ellipse([value * FINER for value in (x - half - left, y - half - top, x + half - left, y + half - top)],
                     color)
    return (x - half, y - half, x + half, y + half), paint


def make_line(places, width, color):
    """A line with round ends and corners."""
    half = width / 2
    xs, ys = zip(*places)

    def paint(draw, left, top):
        """Paints it on a part of the photo."""
        line = [((x - left) * FINER, (y - top) * FINER) for x, y in places]
        draw.line(line, color, max(1, round(width * FINER)), joint='curve')
        for x, y in (line[0], line[-1]):
            draw.ellipse((x - half * FINER, y - half * FINER, x + half * FINER, y + half * FINER), color)
    return (min(xs) - half, min(ys) - half, max(xs) + half, max(ys) + half), paint


def make_text(text, x, y, size):
    """A text with a dark edge, so that it is clear on each ground."""
    font, anchor = load_font(size * FINER), ANCHORS[text.anchor]
    bold = round(size * FINER * BOLD_WIDTH) if text.is_bold else 0
    edge = bold + max(1, round(size * FINER * EDGE_WIDTH))
    low_x, low_y, high_x, high_y = (value / FINER for value in font.getbbox(text.text, anchor=anchor,
                                                                            stroke_width=edge))

    def paint(draw, left, top):
        """Paints it on a part of the photo."""
        place = (x - left) * FINER, (y - top) * FINER
        draw.text(place, text.text, TEXT_EDGE, font, anchor, stroke_width=edge, stroke_fill=TEXT_EDGE)
        draw.text(place, text.text, TEXT, font, anchor, stroke_width=bold, stroke_fill=TEXT)
    return (x + low_x, y + low_y, x + high_x, y + high_y), paint


def split_dashes(places, drawn, empty):
    """The pieces of a dashed line. Very short ones look like dots, because their ends are round."""
    piece, rest, is_drawn = [places[0]], drawn, True
    for (x, y), (end_x, end_y) in zip(places, places[1:]):
        length, done = math.hypot(end_x - x, end_y - y), 0
        while length - done > rest:
            done += rest
            place = x + (end_x - x) * done / length, y + (end_y - y) * done / length
            if is_drawn:
                yield [*piece, place]
            is_drawn = not is_drawn
            piece, rest = [place], drawn if is_drawn else empty
        rest -= length - done
        piece.append((end_x, end_y))
    if is_drawn:
        yield piece
