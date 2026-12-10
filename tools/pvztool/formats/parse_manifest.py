import sys, os, re

from pvztool.formats.pck_tool import Pck

from pvztool.paths import default_pck
PCK = str(default_pck())
MANIFEST = "addons/AdobeAnimateEditor/GeneratedAtlas/AdobeAnimateGlobalAtlasManifest.tres"

def load():
    p = Pck(PCK)
    raw = p.read(p.find(MANIFEST)).decode('utf-8', 'replace')
    p.close()
    return raw

def extract_array(text, key):
    """Find 'key = Array[TYPE](' and return inner content via bracket match."""
    m = re.search(re.escape(key) + r'\s*=\s*Array\[[^\]]*\]\(\s*', text)
    if not m:
        return None
    i = m.end()  # right after '('
    depth = 1
    j = i
    while j < len(text) and depth > 0:
        c = text[j]
        if c == '(':
            depth += 1
        elif c == ')':
            depth -= 1
        j += 1
    return text[i:j-1]

def parse_keys(inner):
    # Array[String]
    return re.findall(r'"([^"]*)"', inner)

def parse_ints(inner):
    return [int(x) for x in re.findall(r'-?\d+', inner)]

def parse_rects(inner):
    out = []
    for m in re.finditer(r'Rect2\(\s*([-\d.]+)\s*,\s*([-\d.]+)\s*,\s*([-\d.]+)\s*,\s*([-\d.]+)\s*\)', inner):
        out.append([float(m.group(1)), float(m.group(2)), float(m.group(3)), float(m.group(4))])
    return out

def main():
    if len(sys.argv) > 1:
        raw = open(sys.argv[1], encoding='utf-8', errors='replace').read()
    else:
        raw = load()
    keys = parse_keys(extract_array(raw, 'SourceKeys'))
    starts = parse_ints(extract_array(raw, 'SourceStarts'))
    counts = parse_ints(extract_array(raw, 'SourceCounts'))
    pages = parse_ints(extract_array(raw, 'MediaAtlasPages'))
    rects = parse_rects(extract_array(raw, 'MediaRects'))
    print("nSources=%d  totalMedia=%d  nPages=%d  nRects=%d" % (len(keys), len(starts), len(pages), len(rects)))
    # test target
    target = "res://Asset/Anime/Character/Plant/Chapter0/PeaShooter/PeaShooter.dat"
    if target in keys:
        i = keys.index(target)
        s, c = starts[i], counts[i]
        print("PeaShooter source idx=%d start=%d count=%d" % (i, s, c))
        print("  MediaAtlasPages[slice]:", pages[s:s+c])
        print("  first 4 MediaRects:", rects[s:s+4])
    else:
        print("target not found in SourceKeys; sample keys:")
        for k in keys[:5]:
            print("   ", k)
    # also map first few sources
    print("--- first 3 sources ---")
    for i in range(3):
        print("  [%d] %s start=%d count=%d" % (i, keys[i], starts[i], counts[i]))

if __name__ == '__main__':
    main()
