"""Writes a picture as an SVG file, for the browser."""
import base64
import os
from xml.sax.saxutils import escape

from shapes import Box, Dots, Ground, Lines, Text

# Lines and dots keep their size when you zoom in. A dot is a line without a length and with a round end.
STYLE = """
svg { font-family: sans-serif }
path { fill: none; stroke-linecap: round; stroke-linejoin: round; vector-effect: non-scaling-stroke }
text { fill: #ebebeb; stroke: #202024; stroke-opacity: 0.7; stroke-width: 0.2em; paint-order: stroke }
.middle { text-anchor: middle }
.end { text-anchor: end }
.bold { font-weight: bold }
"""
# The wheel of the mouse zooms, and you drag the picture. Not on GitHub: it allows no scripts.
SCRIPT = """
const svg = document.documentElement, view = svg.viewBox.baseVal;
let last = null;
svg.setAttribute('width', '100%');
svg.setAttribute('height', '100%');
// From a place on the screen to a place in the picture.
const place = e => new DOMPoint(e.clientX, e.clientY).matrixTransform(svg.getScreenCTM().inverse());
svg.addEventListener('wheel', e => {
    e.preventDefault();
    // The place under the mouse stays where it is.
    const at = place(e), zoom = Math.exp(e.deltaY / 500);
    view.x = at.x - (at.x - view.x) * zoom;
    view.y = at.y - (at.y - view.y) * zoom;
    view.width *= zoom;
    view.height *= zoom;
}, {passive: false});
svg.addEventListener('pointerdown', e => { last = place(e); });
svg.addEventListener('pointerup', () => { last = null; });
svg.addEventListener('pointermove', e => {
    if (!last || !e.buttons)
        return;
    const now = place(e);
    view.x += last.x - now.x;
    view.y += last.y - now.y;
});
"""


def write_svg(picture, file):
    """Writes the file. The folder comes too when it is not there."""
    width, height = (round(side * picture.pixels) for side in picture.view[2:])
    styles = {shape.style for shape in picture.shapes if isinstance(shape, (Lines, Dots))}
    lines = [f'<svg xmlns="http://www.w3.org/2000/svg" style="background: {picture.background}" '
             f'width="{width}" height="{height}" viewBox="{" ".join(map(str, picture.view))}">',
             f'<title>{escape(picture.title)}</title>',
             f'<style>{STYLE}{"".join(sorted(map(write_style, styles)))}</style>',
             *(WRITERS[type(shape)](shape) for shape in picture.shapes),
             f'<script><![CDATA[{SCRIPT}]]></script>', '</svg>', '']
    os.makedirs(os.path.dirname(os.path.abspath(file)), exist_ok=True)
    with open(file, 'w', encoding='utf-8', newline='\n') as svg:
        svg.write('\n'.join(lines))


def write_style(style):
    """The rule for all lines of one style."""
    dash = f'; stroke-dasharray: {" ".join(map(write_number, style.dash))}' if style.dash else ''
    scaling = '; vector-effect: none' if style.is_legend else ''
    hover = f'.{style.name}:hover {{ stroke-width: {style.hover} }}\n' if style.hover else ''
    return (f'.{style.name} {{ stroke: {style.color}; stroke-width: {write_number(style.width)}{dash}{scaling} }}\n'
            f'{hover}')


def write_box(box):
    """A rectangle."""
    return (f'<rect x="{box.x:.0f}" y="{box.y:.0f}" width="{box.width:.0f}" height="{box.height:.0f}" '
            f'rx="{box.round:.0f}" fill="{box.color}"/>')


def write_ground(ground):
    """An image, with its content in the text of the SVG file."""
    return (f'<image x="{ground.x}" y="{ground.y}" width="{ground.width:.1f}" height="{ground.height:.1f}" '
            f'preserveAspectRatio="none" href="data:image/webp;base64,{base64.b64encode(ground.webp).decode()}"/>')


def write_text(text):
    """A text."""
    kinds = ' '.join(kind for kind in (text.anchor if text.anchor != 'start' else '', 'bold' if text.is_bold else '')
                     if kind)
    look = f' class="{kinds}"' if kinds else ''
    return f'<text x="{text.x:.0f}" y="{text.y:.0f}" font-size="{text.size:.0f}"{look}>{escape(text.text)}</text>'


def write_lines(lines):
    """All lines of a shape are one path."""
    return write_path(lines, ''.join(map(write_line, lines.lines)))


def write_dots(dots):
    """One path with a dot at each place: go there, and draw a line without a length."""
    return write_path(dots, ''.join('M{} {}h0'.format(*map(write_number, place)) for place in dots.places))


def write_path(shape, way):
    """A path with the style and the name of its shape."""
    end = f'><title>{escape(shape.name)}</title></path>' if shape.name else '/>'
    return f'<path class="{shape.style.name}" d="{way}"{end}'


def write_line(places):
    """A line through these places: the first one, and then the steps, because small numbers are shorter."""
    steps = [f'{write_number(x - old_x)} {write_number(y - old_y)}'
             for (old_x, old_y), (x, y) in zip(places, places[1:])]
    return 'M{} {}l'.format(*map(write_number, places[0])) + ' '.join(steps).replace(' -', '-')


def write_number(number):
    """A number that is exact to 0.1, as short as possible: 5 and not 5.0."""
    return f'{number:.1f}'.removesuffix('.0')


WRITERS = {Box: write_box, Ground: write_ground, Text: write_text, Lines: write_lines, Dots: write_dots}
