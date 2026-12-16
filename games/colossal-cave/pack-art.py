# Copyright (c) 2026 Gazoodle
# SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
from array import array
import json
from pathlib import Path
import sys

from PIL import Image, ImageOps


SIDE = 360
GAME = Path(__file__).resolve().parent


def rgb565(image, dither=False):
    colours = image.convert('RGB').getdata()
    if dither:
        # Ordered thresholds retain dark gradients when quantising to the dial's 5/6-bit channels.
        bayer = (0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5)
        red_blue = [[(colour * 31 * 16 + step * 255) // 4080 for colour in range(256)] for step in bayer]
        green = [[(colour * 63 * 16 + step * 255) // 4080 for colour in range(256)] for step in bayer]
        pixels = array('H')
        for index, (r, g, b) in enumerate(colours):
            phase = ((index // image.width) & 3) * 4 + (index % image.width) % 4
            levels = red_blue[phase]
            pixels.append(levels[r] << 11 | green[phase][g] << 5 | levels[b])
    else:
        pixels = array('H', ((r >> 3) << 11 | (g >> 2) << 5 | (b >> 3) for r, g, b in colours))
    if sys.byteorder == 'big':
        pixels.byteswap()
    return pixels.tobytes()


def quoted(value):
    return json.dumps(value, ensure_ascii=False)


def build(stage, directory):
    manifest = json.loads((GAME / 'art/manifest.json').read_text())
    if manifest['formatVersion'] != 1:
        raise ValueError('The artwork manifest needs a format version 1 reader')

    dial = stage / 'dial'
    dial.mkdir()
    web_scenes = stage / 'web' / 'scenes'
    web_sprites = stage / 'web' / 'sprites'
    for path in (web_scenes, web_sprites):
        path.mkdir(parents=True)

    scene_offsets = {}
    with (dial / 'rooms').open('wb') as rooms:
        for name, asset in manifest['scenes'].items():
            with Image.open(GAME / asset['master']) as source:
                art = ImageOps.fit(source.convert('RGB'), (SIDE, SIDE), Image.Resampling.LANCZOS)
                raw = rgb565(art, dither=True)
                scene_offsets[name] = rooms.tell()
                rooms.write(raw)
                if name == 'end-of-road':
                    (stage / 'art').write_bytes(raw)
                web = ImageOps.fit(source.convert('RGB'), (840, 840), Image.Resampling.LANCZOS)
                web.save(web_scenes / f'{name}.webp', quality=81, method=4)

    sprite_ids = set()
    sprites = []
    inventory = []
    with (dial / 'sprites').open('wb') as output:
        for group in ('inventory', 'overlays'):
            for key, item in manifest[group].items():
                for state in item['states']:
                    name = state['id']
                    if name in sprite_ids:
                        raise ValueError(f'Duplicate sprite ID {name}')
                    sprite_ids.add(name)
                    with Image.open(GAME / state['master']) as source:
                        source = source.convert('RGBA')
                        box = source.getchannel('A').getbbox()
                        if not box:
                            raise ValueError(f'Sprite {name} has no visible pixels')
                        source = source.crop(box)
                        source.thumbnail((480, 480), Image.Resampling.LANCZOS)
                        source.save(web_sprites / f'{name}.webp', quality=85, method=4)
                        source.thumbnail((192, 192), Image.Resampling.LANCZOS)
                        width, height = source.size
                        sprites.append(f'  {{{quoted(name)}, {output.tell()}, {width}, {height}}},')
                        output.write(rgb565(source))
                        output.write(source.getchannel('A').tobytes())
                    if group == 'inventory':
                        inventory.append(f'  {{{int(key)}, {quoted(name)}, {quoted(state["label"])}}},')

    frames = []
    for key, location in manifest['locations'].items():
        if location['kind'] == 'internal':
            if location['frames'] or not all(str(outcome) in manifest['locations'] for outcome in location['outcomes']):
                raise ValueError(f'Invalid internal location {key}')
            continue
        if not location['frames']:
            raise ValueError(f'No artwork for location {key}')
        for frame in location['frames']:
            scene = frame['scene']
            overlays = frame.get('overlays', [])
            if len(overlays) > 1 or any(name not in sprite_ids for name in overlays):
                raise ValueError(f'Invalid frame overlays for location {key}')
            fields = (key, quoted(frame['state']), quoted(scene), quoted(location['title']),
                      str(scene_offsets[scene]), quoted(''.join(overlays)))
            frames.append('  {' + ', '.join(fields) + '},')

    (directory / 'asset_index.h').write_text('''// Generated from art/manifest.json by pack-art.py.
inline constexpr Frame frames[] = {
''' + '\n'.join(frames) + '\n};\ninline constexpr Sprite sprites[] = {\n' + '\n'.join(sprites)
        + '\n};\ninline constexpr InventoryArt inventory_art[] = {\n' + '\n'.join(inventory) + '\n};\n')


if __name__ == '__main__':
    build(Path(sys.argv[1]), Path(sys.argv[2]))
