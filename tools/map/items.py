"""Writes tools/map/map.json from what the tables of the original say.

    python3 tools/map/items.py
"""
import json
import os
import sys

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import city  # noqa: E402
import dis  # noqa: E402
import memory  # noqa: E402
import shapes  # noqa: E402

M, PLACE = memory.load()
ITEMS = []


def add(name, kind, first, length, used_by='', **more):
    item = {'id': name, 'kind': kind, 'address': '0x%04X' % first, 'length': length,
            'pieces': [{'file': 1, 'offset': a, 'length': n} for a, n in memory.pieces(first, length, PLACE)]}
    item.update(more)
    if used_by:
        item['used_by'] = used_by
    ITEMS.append(item)


def main():
    add('screen/loading', 'screen', 0x4000, 6912, 'the panel stays on the screen for all of the game')
    seen = set()
    for n in range(city.STREETS):
        first, rows, swap, attr = city.street(n)
        if first not in seen:
            seen.add(first)
            add('street/%02d' % n, 'rows', first, rows, 'the row lists from the table at 0xD348', attribute=attr, swap=swap)
    for name, first, rows, chars in (
            ('last-fight', 0x63BF, 5, 'city'), ('store', 0x63C4, 5, 'city'), ('briefing', 0x63C9, 5, 'text'), ('scrapyard', 0x63CE, 5, 'text'),
            ('menu', 0x63D3, 10, 'text'), ('decision', 0x63DD, 3, 'text'), ('all-chords', 0x63E0, 5, 'text'), ('not-all-chords', 0x63E5, 4, 'text'),
            ('victory', 0x63E9, 4, 'text'), ('game-over', 0x63ED, 4, 'text'), ('choice', 0x63F1, 3, 'text'), ('grave-error', 0x63F4, 4, 'text')):
        add('place/' + name, 'rows', first, rows, characters=chars)
    add('blocks/characters', 'blocks', 0x6400, 0x1000, '16 characters for each block, 4 down and then to the right')
    add('blocks/rows', 'row-table', 0x7400, 0x0800, '8 bytes for each row, 6 of them used')
    for g, (wide, high, at) in shapes.GROUPS.items():
        for k, a in enumerate(at):
            add('%s/%d' % (g, k), 'masked', a, wide * 2 * high, width_bytes=wide, height=high)
    add('text/characters', 'font', 0xDE00, 0x0400, 'letters, digits, the menu, the briefing, the scrapyard', count=128)
    add('city/characters', 'font', 0xE600, 0x0800, 'streets, the store, the last fight', count=256)
    for k, who in enumerate(('gwildor', 'he-man', 'teela', 'skeletor')):
        add('face/' + who, 'bitmap', 0xE200 + 256 * k, 240, 'the table at 0xA606', width_bytes=6, height=40)
        add('face/' + who + '-mouth', 'bitmap', 0xE2F0 + 256 * k, 16, 'the table at 0xA606', width_bytes=2, height=8)
    at = 0xD6D8
    for name in ('scrapyard', 'store', 'rooftops', 'no-code-uses-it', 'skeletor-talks', 'enter-scrapyard', 'chord', 'enter-store', 'rooftop', 'find-disk', 'land-disk', 'face-skeletor'):
        end = M.index(0xFF, at)
        add('text/' + name, 'text', at, end + 1 - at)
        at = end + 1
    add('tune/menu', 'tune', 0xDBD4, 12 + 288, 'the player at 0xDB01')
    for name, first, n in (
            ('fight/moves', 0xAF8B, 0xB27F - 0xAF8B), ('hero/turns', 0xC5A3, 24), ('hero/walk', 0xC5BB, 64), ('soldier/pictures', 0xC4D2, 32),
            ('burst/pictures', 0xC507, 10), ('runner/pictures', 0xC44E, 8), ('store/windows', 0xA93F, 16), ('soldier/rings', 0xC2D3, 32),
            ('street/colours', 0xD290, 46), ('street/exit-table', 0xD2BE, 92), ('street/swaps', 0xD31A, 46), ('street/map-table', 0xD348, 92),
            ('street/exits', 0xD3A4, 0xD5B9 - 0xD3A4), ('score/amounts', 0xC7EF, 56), ('score/digits', 0xC7E7, 8), ('clock/parts', 0xCD47, 56),
            ('attributes/lists', 0xCDBD, 0xCE9A - 0xCDBD), ('face/table', 0xA606, 20), ('shot/pictures', 0xC9ED, 120), ('beam/pictures', 0xCAD3, 22),
            ('compass/pictures', 0xC72E, 48), ('note/pictures', 0xC7AE, 16), ('note/colours', 0xC77F, 8), ('sword/point', 0xC8A6, 10), ('shift/masks', 0xB804, 62),
            ('state/things', 0xB864, 0x76), ('state/shots', 0xC0D7, 153), ('state/beams', 0xBF94, 25)):
        add(name, 'table' if not name.startswith('state') else 'state', first, n)
    code, _ = dis.follow(M, [0xA100, 0xB628, 0xB736, 0xD943], lo=0x5B00)
    taken = set()
    for i in ITEMS:
        a = int(i['address'], 16)
        taken.update(range(a, a + i['length']))
    own = set()
    for a, (n, _) in code.items():
        own.update(range(a, a + n))
    own -= taken
    run = None
    for a in range(0xA100, 0x10001):
        if a in own and run is None:
            run = a
        elif a not in own and run is not None:
            if a - run > 2:
                add('code/%04x' % run, 'code', run, a - run)
            run = None
    with open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'map.json'), 'w') as f:
        f.write('[\n' + ',\n'.join(' ' + json.dumps(i) for i in sorted(ITEMS, key=lambda i: int(i['address'], 16))) + '\n]\n')
    print(len(ITEMS), 'items')


if __name__ == '__main__':
    main()
