"""Read files from the MPQ archives of a WoW 3.3.5a client. Only what the map tiles need: zlib and bzip2."""
import bz2
import os
import struct
import zlib

ARCHIVES = ('patch-3', 'patch-2', 'patch', 'lichking', 'expansion', 'common-2', 'common')  # the newest first

FLAG_COMPRESSED = 0x00000200
FLAG_ENCRYPTED = 0x00010000
FLAG_SINGLE_UNIT = 0x01000000
FLAG_EXISTS = 0x80000000


def _crypt_table():
    """The 1280 numbers that the game uses for all its keys and hashes."""
    table, seed = [0] * 0x500, 0x00100001
    for i in range(0x100):
        for j in range(i, i + 0x500, 0x100):
            seed = (seed * 125 + 3) % 0x2AAAAB
            high = (seed & 0xFFFF) << 16
            seed = (seed * 125 + 3) % 0x2AAAAB
            table[j] = high | (seed & 0xFFFF)
    return table


_TABLE = _crypt_table()


def _hash(name, kind):
    """The number of a name. An archive has no names, only these: kinds 1 and 2 find a file, kind 3 makes a key."""
    a, b = 0x7FED7FED, 0xEEEEEEEE
    for c in name.upper().replace('/', '\\').encode('latin-1'):
        a = _TABLE[(kind << 8) + c] ^ ((a + b) & 0xFFFFFFFF)
        b = (c + a + b + (b << 5) + 3) & 0xFFFFFFFF
    return a


def _decrypt(data, key):
    """The two tables of an archive are encrypted. Gives their numbers."""
    out, b = [], 0xEEEEEEEE
    for value in struct.unpack(f'<{len(data) // 4}I', data):
        b = (b + _TABLE[0x400 + (key & 0xFF)]) & 0xFFFFFFFF
        value ^= (key + b) & 0xFFFFFFFF
        key = (((~key << 21) + 0x11111111) & 0xFFFFFFFF) | (key >> 11)
        b = (value + b + (b << 5) + 3) & 0xFFFFFFFF
        out.append(value)
    return out


def _unpack(data, size):
    """One piece of a file. The first byte says how it was made smaller."""
    # A piece that did not get smaller is stored as it was.
    if len(data) >= size:
        return data
    kind, data = data[0], data[1:]
    if kind == 0x02:
        return zlib.decompress(data)
    if kind == 0x10:
        return bz2.decompress(data)
    raise ValueError(f'compression {kind:#x} is not supported')


class Archive:
    """One .MPQ file: a list of names (as numbers), and for each one where its content is."""

    def __init__(self, path):
        """Read the two tables of the archive. The files themselves come later, when somebody asks."""
        self.file = open(path, 'rb')
        head = self.file.read(44)
        if head[:4] != b'MPQ\x1a':
            raise ValueError(f'{path} is not an MPQ archive')
        version, shift, hash_pos, block_pos, hashes, blocks = struct.unpack('<HHIIII', head[12:32])
        high_blocks, hash_high, block_high = struct.unpack('<QHH', head[32:44]) if version else (0, 0, 0)
        self.sector = 512 << shift
        table = _decrypt(self._read(hash_pos | hash_high << 32, hashes * 16), _hash('(hash table)', 3))
        self.names = {(table[i], table[i + 1]): table[i + 3] for i in range(0, len(table), 4) if table[i + 3] < blocks}
        table = _decrypt(self._read(block_pos | block_high << 32, blocks * 16), _hash('(block table)', 3))
        self.blocks = [tuple(table[i:i + 4]) for i in range(0, len(table), 4)]
        self.high = struct.unpack(f'<{blocks}H', self._read(high_blocks, blocks * 2)) if high_blocks else None

    def _read(self, position, size):
        """Some bytes of the archive."""
        self.file.seek(position)
        return self.file.read(size)

    def read(self, name):
        """The content of a file, or None when this archive does not have it."""
        index = self.names.get((_hash(name, 1), _hash(name, 2)))
        if index is None:
            return None
        position, packed, size, flags = self.blocks[index]
        if not flags & FLAG_EXISTS or not size:
            return None
        if flags & FLAG_ENCRYPTED:
            raise ValueError(f'{name} is encrypted')
        data = self._read(position | (self.high[index] << 32 if self.high else 0), packed)
        if not flags & FLAG_COMPRESSED:
            return data
        if flags & FLAG_SINGLE_UNIT:
            return _unpack(data, size)
        # A large file is in pieces of one size. In front of them stands where each piece starts.
        count = (size + self.sector - 1) // self.sector
        offsets = struct.unpack(f'<{count + 1}I', data[:count * 4 + 4])
        return b''.join(_unpack(data[offsets[i]:offsets[i + 1]], min(self.sector, size - i * self.sector))
                        for i in range(count))


class Client:
    """The archives of a client. The newest archive that has a file wins."""

    def __init__(self, folder):
        """The folder of the game, or the folder with its archives."""
        data = os.path.join(folder, 'Data')
        if not os.path.exists(os.path.join(data, 'common.MPQ')):
            data = folder
        paths = (os.path.join(data, f'{name}.MPQ') for name in ARCHIVES)
        self.archives = [Archive(p) for p in paths if os.path.exists(p)]
        if not self.archives:
            raise SystemExit(f'No game client in {folder}: there is no Data/common.MPQ')

    def read(self, name):
        """The content of a file, or None when no archive has it."""
        for archive in self.archives:
            content = archive.read(name)
            if content is not None:
                return content
        return None
