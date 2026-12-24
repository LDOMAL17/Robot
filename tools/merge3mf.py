"""Merge the CAD kernel's plate 2 and 3 3mf files into one 256 mm plate."""
import re, sys, zipfile
a, b, out = sys.argv[1:]
files = [zipfile.ZipFile(f) for f in (a, b)]
def get(z, n): return z.read(n).decode()
objs, meta, slic, ranges, bases = [], [], [], [], []
for z in files:
    model = get(z, '3D/3dmodel.model')
    bases += re.findall(r'<base [^>]*/>', model)
    objs += re.findall(r'<object id="\d+".*?</object>', model, re.S)
    meta += re.findall(r'<object id="\d+">.*?</object>', get(z, 'Metadata/model_settings.config'), re.S)
    slic += re.findall(r'<object id="\d+">.*?</object>', get(z, 'Metadata/Slic3r_PE_model.config'), re.S)
    ranges += re.findall(r'<object id="\d+">.*?</object>', get(z, 'Metadata/layer_config_ranges.xml'), re.S)
assert len(objs) == len(meta) == len(slic) == len(ranges) == len(bases)
V = re.compile(r'<vertex x="([^"]+)" y="([^"]+)" z="([^"]+)"')
boxes = []
for o in objs:
    v = [tuple(map(float, t)) for t in V.findall(o)]
    boxes.append(([min(c) for c in zip(*v)], [max(c) for c in zip(*v)]))
# Shelf pack, widest-deepest first, 10 mm apart; y starts above the X1C's front-left cutout.
x, y, row, place = 3.0, 35.0, 0.0, {}
for i in sorted(range(len(objs)), key=lambda i: -(boxes[i][1][1] - boxes[i][0][1])):
    w, d = (boxes[i][1][k] - boxes[i][0][k] for k in (0, 1))
    if x + w > 253: x, y, row = 3.0, y + row + (14 if y == 35.0 else 8), 0.0
    place[i] = (x - boxes[i][0][0], y - boxes[i][0][1], -boxes[i][0][2])
    x, row = x + w + 10, max(row, d)
    assert y + d <= 250, 'does not fit'
def move(i, o):
    dx, dy, dz = place[i]
    o = V.sub(lambda m: f'<vertex x="{float(m[1])+dx:.4f}" y="{float(m[2])+dy:.4f}" z="{float(m[3])+dz:.4f}"', o)
    o = re.sub(r'^<object id="\d+"', f'<object id="{i+2}"', o)
    return re.sub(r'pindex="\d+"', f'pindex="{i}"', o)
head = get(files[0], '3D/3dmodel.model').split('<basematerials')[0]
model = head + '<basematerials id="1">' + ''.join(bases) + '</basematerials>' + ''.join(move(i, o) for i, o in enumerate(objs)) \
    + '</resources><build>' + ''.join(f'<item objectid="{i+2}"/>' for i in range(len(objs))) + '</build></model>'
def renum(lst, start, part=False):
    res = []
    for i, m in enumerate(lst):
        m = re.sub(r'^<object id="\d+"', f'<object id="{i+start}"', m)
        if part: m = re.sub(r'<part id="\d+"', f'<part id="{i+start}"', m)
        res.append(m)
    return ''.join(res)
new = {'3D/3dmodel.model': model,
       'Metadata/model_settings.config': f'<?xml version="1.0" encoding="UTF-8"?><config>{renum(meta, 2, True)}</config>',
       'Metadata/Slic3r_PE_model.config': f'<?xml version="1.0" encoding="UTF-8"?><config>{renum(slic, 2)}</config>',
       'Metadata/layer_config_ranges.xml': f'<?xml version="1.0" encoding="UTF-8"?><objects>{renum(ranges, 1)}</objects>'}
with zipfile.ZipFile(out, 'w', zipfile.ZIP_DEFLATED) as z:
    for n in files[0].namelist(): z.writestr(n, new.get(n, files[0].read(n)))
import xml.dom.minidom
with zipfile.ZipFile(out) as z:
    for n in new: xml.dom.minidom.parseString(z.read(n))
print(len(objs), 'objects, packed to y', round(y + row, 1))
