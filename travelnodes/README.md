# The pictures of the travel nodes

Each folder has the date and the time when it was made. The one that you see on GitHub belongs to the nodes that come
with the module. In a folder are:

| Picture | What is in it |
|---|---|
| `worldmap.webp` | A photo of the whole world: all four continents, the ships and portals between them, and all numbers. The file beside this page is a copy, for the first page of the project |
| `continent/` | Each continent as an `.svg` that you can zoom, and a photo of it as `.webp` |
| `dungeons/`, `raids/`, `battlegrounds/` | One picture for each of them, as `.svg` and as `.webp` |
| `other/` | The Deeprun Tram, the start area of the death knights, the PvP halls and the airships |

The travel nodes are dots. A yellow line between them follows a road, red dots are a short cut over open ground. Ships
and zeppelins are orange lines, portals pink ones. Download an `.svg` and open it in your browser: turn the wheel of
the mouse to zoom, drag the picture, and point at a dot, a ship or a portal to see its name.

Everything about the travel nodes is on one page of the wiki, with all commands, what the colours mean, and the tools:
[how bots find their way](../wiki/playerbots-travelnode-system.md).

For the nodes of your own server: type `make node-images` in the folder of the module. It makes a new folder here each
time. Git ignores those folders.
