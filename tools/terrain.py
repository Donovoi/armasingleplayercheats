"""Generate a native Reforger terrain from the kit's open geographic data.
Python 3.11+, NumPy, Pillow and ispc_texcomp 1.0.1. Run only to rebuild the checked-in map.
"""
import base64
import io
import struct
from pathlib import Path

import ispc_texcomp as bc
import numpy as np
from PIL import Image

root = Path(__file__).resolve().parents[1]
addon = root / 'Mods/OmegaAtlas'
worlds = addon / 'Worlds'
folder = worlds / 'Atlas'
tiles = folder / '.Data'
W, H, CELL = 2048, 1024, 32
TILE = 128
HEIGHT_UNIT = 0.0625
OFFSET = -512


def chunk(tag, payload):
    return tag + struct.pack('>I', len(payload)) + payload


def resource(*parts):
    return chunk(b'FORM', b'TERR' + chunk(b'VERS', struct.pack('<I', 9)) + b''.join(parts))


def assets():
    data = (root / 'Earth/geodata.js').read_text(encoding='utf8')
    def decode(key):
        encoded = data.split('const ' + key + '="')[1].split('base64,')[1].split('"')[0]
        return Image.open(io.BytesIO(base64.b64decode(encoded)))
    return decode('earthTexture'), decode('earthHeight'), decode('landMask')


def elevation(relief, water):
    # North is positive Z. Sample corners rather than pixel centres.
    size = (W+1, H+1)
    raw = np.array(relief.resize(size, Image.Resampling.BILINEAR), dtype=np.float32)[::-1]
    ocean = np.array(water.resize(size, Image.Resampling.BOX))[::-1] > 127
    z = np.where(ocean, -np.clip(6+raw[:, :, 1]*.24, 6, 72),
                 8 + raw[:, :, 0]*3.25)
    z[:, -1] = z[:, 0]
    return z


def encode_height(h):
    return np.rint((h-OFFSET)/HEIGHT_UNIT).clip(0, 65535).astype('<u2')


def terrain():
    header = struct.pack('<4I3fI', W+1, H+1, 33, 4, CELL, HEIGHT_UNIT, OFFSET, 9)
    mat = b'{B7455636ABA4F383}Terrains/Common/Surfaces/Dirt_01.emat\0'
    mats = struct.pack('<HI', 8, len(mat))+mat
    return resource(chunk(b'HEAD', header), chunk(b'TEXS', struct.pack('<HHH', 256, 256, 0)),
                    chunk(b'MATS', mats), chunk(b'GRAS', struct.pack('<fH', 10, 0)))


def tile_data(heights, x, y):
    bounds = bytearray()
    layers = bytearray()
    mats = bytearray()
    for j in range(4):
        for i in range(4):
            part = heights[j*32:j*32+33, i*32:i*32+33]
            lo, hi = int(part.min()), int(part.max())
            # Conservative bounds at each block LOD, including the local relief.
            span = hi-lo
            error = min(1.0, span * HEIGHT_UNIT / CELL)
            bounds.extend(struct.pack('<9f', lo, hi, span, span*HEIGHT_UNIT,
                                      error*.125, error*.25, error*.5, error, span*HEIGHT_UNIT))
            block = (y*4+j)*(W//32)+x*4+i
            layers.extend(struct.pack('<II', block, 1))
            mats.extend(chunk(b'BMAT', struct.pack('<HHI', 4*x+i, 4*y+j, 1)))
    return resource(chunk(b'HGHT', heights.tobytes()), chunk(b'BERR', bounds),
                    chunk(b'LRS2', layers), chunk(b'TMAT', mats))


def edds(img, linear=False):
    """BC7 terrain mips, smallest first, DX10 linear normals or sRGB albedo."""
    width, height = img.size
    img = img.convert('RGBA')
    mips = []
    while True:
        surface = img
        if min(img.size)<4:
            surface = img.resize((max(img.width,4),max(img.height,4)), Image.Resampling.NEAREST)
        image = bc.RGBASurface(surface.tobytes(), surface.width, surface.height)
        mips.append(bc.compress_blocks_bc7(image, bc.BC7EncSettings.from_profile('ultrafast')))
        if img.size == (1, 1):
            break
        img = img.resize((max(1, img.width//2), max(1, img.height//2)), Image.Resampling.BOX)
    header = struct.pack('<4s7I', b'DDS ', 124, 0xa1007, height, width, len(mips[0]), 0, len(mips))
    header += struct.pack('<11I', 0, 0x31464e45, *([0]*9))
    header += struct.pack('<II4s10I', 32, 4, b'DX10', *([0]*5), 0x401008, 0, 0, 0, 0)
    header += struct.pack('<5I', 98 if linear else 99, 3, 0, 1, 0)
    assert len(header) == 148
    mips.reverse()
    return header + b''.join(struct.pack('<4sI', b'COPY', len(m)) for m in mips) + b''.join(mips)


def generate():
    tiles.mkdir(parents=True, exist_ok=True)
    colour, relief, sea = assets()
    height = elevation(relief, sea)
    # A level flight line on dry land with clear approaches.
    bx, by = 320, 576
    # A volcanic island apron and 1.92 km runway, east of the spawn.
    y, x = np.indices(height.shape)
    r = np.hypot(np.maximum(0, np.abs(x-bx-25)-31), (y-by)*1.4)
    island = 14 - 4 * np.maximum(0, r-6)
    height = np.maximum(height, island)
    (folder/'Atlas.terr').write_bytes(terrain())
    h = encode_height(height)
    dz, dx = np.gradient(height, CELL)
    norm = np.sqrt(1+dx*dx+dz*dz)
    normal = np.stack((-dx/norm, dz/norm, 1/norm), axis=-1)
    normals = Image.fromarray(np.uint8(127.5 + 127.5 * normal[::-1])).resize((2*W, 2*H))
    photo = colour.resize((W*2, H*2), Image.Resampling.LANCZOS)
    map_pic = Image.composite(Image.new('RGB', photo.size, (25, 83, 121)), photo,
                              sea.resize(photo.size, Image.Resampling.LANCZOS))
    from PIL import ImageDraw
    draw = ImageDraw.Draw(map_pic)
    x, y = bx*2, (H-by)*2
    draw.rounded_rectangle((x-20,y-12,x+120,y+12), radius=11, fill=(113,128,82))
    draw.rectangle((x-10,y-3,x+110,y+3), fill=(78,84,84))
    draw.rectangle((x-6,y-9,x+17,y), fill=(103,103,98))
    (worlds/'AtlasChart.edds').write_bytes(edds(map_pic.resize((2048,1024))))
    # The map UI uses a north-up chart. On the ground, texture row zero
    # is the south edge of each tile, just like the height samples.
    # The terrain shader relights the surface, so use a lower albedo
    # than the printed chart and neutral sand for the shallow seabed.
    rgb = np.asarray(map_pic, dtype=np.float32).copy()
    rgb[np.all(rgb == (25, 83, 121), axis=2)] = (118, 126, 98)
    albedo = Image.fromarray(np.uint8(np.clip((rgb-105)*.62+46, 16, 151)))
    for j in range(H//TILE):
        for i in range(W//TILE):
            x, z = i*TILE, j*TILE
            tile = h[z:z+TILE+1, x:x+TILE+1]
            name = 'Atlas_' + str(j*(W//TILE)+i)
            (tiles/(name+'.ttile')).write_bytes(tile_data(tile,i,j))
            box = (2*x, 2*(H-z-TILE), 2*(x+TILE), 2*(H-z))
            (tiles/(name+'_supertexture.edds')).write_bytes(edds(albedo.crop(box).transpose(Image.Transpose.FLIP_TOP_BOTTOM)))
            (tiles/(name+'_normal.edds')).write_bytes(edds(normals.crop(box).transpose(Image.Transpose.FLIP_TOP_BOTTOM), True))


if __name__ == '__main__':
    generate()
