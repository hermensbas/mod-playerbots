"""What a picture is made of. picture.py makes the list of shapes, and svg.py and paint.py each draw the same list: a
file for the browser, and a photo. All places and sizes are in the units of the picture."""
from dataclasses import dataclass, field


@dataclass(frozen=True)
class Style:
    """How a line looks."""
    name: str
    color: str
    width: float  # in pixels: a line stays as thin when you zoom in. In a legend: in the units of the picture
    dash: tuple = ()  # how long it is drawn, and how long not
    hover: float = 0  # the width while the mouse points at it
    is_legend: bool = False


@dataclass
class Box:
    """A filled rectangle with round corners."""
    x: float
    y: float
    width: float
    height: float
    round: float
    color: str


@dataclass
class Ground:
    """An image of the land or of a building."""
    x: float
    y: float
    width: float
    height: float
    webp: bytes


@dataclass
class Text:
    """A text. x is its start, its middle or its end, and y is the line that the letters stand on."""
    text: str
    x: float
    y: float
    size: float
    anchor: str = 'start'  # or middle, or end
    is_bold: bool = False


@dataclass
class Lines:
    """One or more lines of the same style. Each one is a list of places."""
    style: Style
    lines: list
    name: str = ''  # for when the mouse points at it


@dataclass
class Dots:
    """A dot at each of these places."""
    style: Style
    places: list
    name: str = ''


@dataclass
class Picture:
    """A finished list of shapes. What comes later is on top of what comes before it."""
    title: str
    background: str
    view: list  # left, top, width and height
    shapes: list = field(default_factory=list)

    @property
    def pixels(self):
        """How many pixels one unit has, when the longest side of the picture has LONGEST of them."""
        return LONGEST / max(self.view[2:])


LONGEST = 3600  # pixels
