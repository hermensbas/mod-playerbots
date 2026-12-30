"""The files of a WoW 3.3.5a client. This only reads them."""
import functools
import os
import struct

from mpq import Client


@functools.cache
def _open_client_of(folder, _process):
    """Opens a client one time for each process. The cache needs the number of the process, and this function not."""
    return Client(folder)


def open_client(folder):
    """The game client. Each process opens its own: two of them cannot read from the same open file."""
    return _open_client_of(folder, os.getpid())


def read_chunks(data):
    """The parts of a map file or a building, by their names of four letters."""
    chunks, position = {}, 0
    while data and position + 8 <= len(data):
        # Each part starts with its name, written backwards, and its size.
        name, size = struct.unpack_from('<4sI', data, position)
        chunks[name[::-1].decode('latin-1')] = data[position + 8:position + 8 + size]
        position += 8 + size
    return chunks


def read_name(names, start):
    """One name from a list of names. A zero ends each of them."""
    return names[start:names.index(b'\0', start)].decode('latin-1')
