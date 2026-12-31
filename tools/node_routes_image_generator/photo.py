"""Takes a photo of a picture with Chrome, for a page that cannot show a large SVG file, such as the README on GitHub."""
import re
import shutil
import subprocess
from pathlib import Path
from tempfile import TemporaryDirectory

from PIL import Image

CHROMES = ('google-chrome', 'google-chrome-stable', 'chromium', 'chromium-browser', 'chrome',
           r'C:\Program Files\Google\Chrome\Application\chrome.exe')
SHARPNESS = 2  # the photo has this many pixels for one of the picture, so that you can read the small names
QUALITY = 88  # of 100
MAX_SECONDS = 180


def take_photo(picture):
    """Makes a .webp file next to this SVG file, and returns it. Without Chrome or Chromium there is none."""
    chrome = next(filter(None, map(shutil.which, CHROMES)), None)
    if not chrome:
        return None

    picture = Path(picture).resolve()
    width, height = read_size(picture)
    # Chromium from the shop of Ubuntu may not write in /tmp, so everything stays in the folder of the picture.
    with TemporaryDirectory(dir=picture.parent, ignore_cleanup_errors=True) as folder:
        screenshot = Path(folder) / 'screenshot.png'
        subprocess.run([chrome, '--headless=new', '--disable-gpu', '--hide-scrollbars', '--no-first-run',
                        f'--user-data-dir={Path(folder) / "chrome"}', f'--window-size={width},{height}',
                        f'--force-device-scale-factor={SHARPNESS}', '--virtual-time-budget=20000',
                        f'--screenshot={screenshot}', picture.as_uri()],
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=MAX_SECONDS, check=False)
        if not screenshot.exists():
            return None

        photo = picture.with_suffix('.webp')
        with Image.open(screenshot) as image:
            image.convert('RGB').save(photo, quality=QUALITY)
    return photo


def read_size(picture):
    """The width and the height in pixels, from the first line of the SVG file."""
    with open(picture, encoding='utf-8') as file:
        first_line = file.readline()
    return [int(re.search(rf' {side}="(\d+)"', first_line)[1]) for side in ('width', 'height')]
