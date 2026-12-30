"""An airship from above. The minimap has no picture of it, so this draws its 3D model."""
import io
import math
import struct

from PIL import Image, ImageDraw

from client import read_chunks, read_name

ROOM_HEADER = 68  # bytes before the parts of a room
DARKEST, LIGHTEST = 0.6, 1.7  # the light on a steep face, and on a flat one


def draw_model(client, file, view, pixels):
    """The model in this piece of the map, as an image of so many pixels wide."""
    left, top, width, height = view
    yard = pixels / width  # pixels
    image = Image.new('RGBA', (pixels, round(height * yard)))
    draw = ImageDraw.Draw(image)
    # The lowest faces first: what is above them hides them.
    for corners, color in sorted(read_faces(client, file), key=lambda face: sum(z for _, _, z in face[0])):
        light = DARKEST + (LIGHTEST - DARKEST) * flatness(corners)
        # In a model x is north and y is west, as in the game.
        draw.polygon([((-y - left) * yard, (-x - top) * yard) for x, y, _ in corners],
                     tuple(min(255, round(value * light)) for value in color))
    return image


def flatness(corners):
    """1 for a flat face, such as a floor, and 0 for a wall."""
    (ax, ay, az), (bx, by, bz), (cx, cy, cz) = corners
    # The line that stands straight on the face, and how much of it goes up.
    x = (by - ay) * (cz - az) - (bz - az) * (cy - ay)
    y = (bz - az) * (cx - ax) - (bx - ax) * (cz - az)
    z = (bx - ax) * (cy - ay) - (by - ay) * (cx - ax)
    return abs(z) / (math.hypot(x, y, z) or 1)


def read_faces(client, file):
    """The faces of a model that you can see: the three corners, and the colour."""
    model = read_chunks(client.read(file))
    colors = read_colors(client, model)
    rooms, = struct.unpack_from('<I', model['MOHD'], 4)
    for i in range(rooms):
        # Each room has its own file.
        room = read_chunks(read_chunks(client.read(f'{file[:-4]}_{i:03d}.wmo'))['MOGP'][ROOM_HEADER:])
        corners = list(struct.iter_unpack('<3f', room['MOVT']))
        materials = struct.iter_unpack('<2B', room['MOPY'])
        for (_, material), face in zip(materials, struct.iter_unpack('<3H', room['MOVI'])):
            # A face without a material is only a wall for walking, that you do not see.
            if material < len(colors) and colors[material]:
                yield [corners[corner] for corner in face], colors[material]


def read_colors(client, model):
    """The colour of each material: the middle of all colours of its texture. None for nets and glass."""
    colors = []
    for _, _, is_transparent, name in struct.iter_unpack('<4I48x', model['MOMT']):
        texture = client.read(read_name(model['MOTX'], name))
        if texture and not is_transparent:
            image = Image.open(io.BytesIO(texture)).convert('RGB')
            colors.append(image.resize((1, 1), Image.Resampling.BOX).getpixel((0, 0)))
        else:
            colors.append(None)
    return colors
