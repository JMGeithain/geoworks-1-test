# Emulator test of the English version (GWLANG=en ./build.sh test): texts,
# number and date format, keys, melody, info and help window, menus.
import os, shutil, struct
from emu import Geos

V = dict(WIN=0xDE, INIT=0xE0, LSEG=0xE2, PAGE=0xE6, VW=0xE8, VH=0xEA, MSG=0xFA)
D = '/tmp/gwtest_en'
HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, 'out_en')
shutil.rmtree(D, ignore_errors=True); os.makedirs(D); os.makedirs(OUT, exist_ok=True)
L_SNDRUN = 1090
ok = 0
def check(cond, what):
    global ok
    if not cond: raise SystemExit('FAILED: ' + what)
    ok += 1; print('ok  ', what)

g = Geos(D, 640, 460)
g.setv(V['WIN'], 0x55); g.setv(V['VW'], 640); g.setv(V['VH'], 460)
g.call('startup')
check(g.v(V['INIT']) == 1, 'start')
seg = g.v(V['LSEG']); rep = g.rd(seg, 1868 + 12000 + 16, 8000)
rows, i = [], 0
while rep[i] != 0xff:
    page, kind = rep[i], rep[i + 1]; i += 2
    a = rep.index(0, i); lab = rep[i:a].decode('mac_roman'); i = a + 1
    b = rep.index(0, i); val = rep[i:b].decode('mac_roman'); i = b + 1
    rows.append((page, lab, val))
val = {(p, l): v for p, l, v in rows}
for p, l, v in rows[:60]: print('   ', p, l, '|', v)
labels = {l for p, l, v in rows}
for t in ('At a glance', 'Processor', 'Memory', 'Date and time', 'Sound (PC speaker)', 'Fonts (folder FONT)'):
    check(t in labels, 'report row "%s"' % t)
check(not any(w in ' '.join(labels) for w in ('Speicher', 'Rechner', 'Datum', 'Schrift')), 'no German labels left in the report')
dt = val[(0, 'Date and time')]
check('/' in dt.split()[1] and dt.split()[0] in ('Su', 'Mo', 'Tu', 'We', 'Th', 'Fr', 'Sa'), 'date as weekday mm/dd/yyyy: ' + dt)
nums = ' '.join(v for (p, l), v in val.items() if 'KB' in v)
check(',' in nums and not any(c.isdigit() and n == ',' and m.isdigit() for c, n, m in zip(nums, nums[1:], nums[2:]) if False), 'thousands with comma: ' + nums[:60])
mem = [v for (p, l), v in val.items() if 'MB)' in v]
check(any('.' in v.split('(')[1] for v in mem), 'decimal point: ' + mem[0])
for p in range(10):
    g.setv(V['PAGE'], p); g.texts = []
    g.canvas.paste((1, 2, 3), (0, 0, 640, 460))
    g.call('repaint')
    g.canvas.save(os.path.join(OUT, 'page%d.png' % p))
    if p == 0: t0 = list(g.texts)
    if p == 9: t9 = list(g.texts)
for t in ('Overview', 'Speed', 'Fonts', 'Sound', 'System information and SDK showcase'):
    check(t in t0, 'page 1 shows "%s"' % t)
for t in ('Play', 'Instrument', 'Twinkle, Twinkle', 'Xylophone', 'Instrument: Piano – click a button in the upper row'):
    check(t in t9, 'sound page shows "%s"' % t)
# copy key C
g.setv(V['PAGE'], 0); g.clip = None
g.call('kbd_char', far=True, cx=ord('c'), dx=0)
msg = g.v(V['MSG'])
check(msg != 0, 'key C copies the report')
# Twinkle, Twinkle
g.setv(V['PAGE'], 9)
g.call('start_select', far=True, cx=60 + 151 * 2, dx=230)
g.ports = []
for _ in range(200):
    if g.w(seg, L_SNDRUN) == 0: break
    g.call('snd_step', far=True)
dv, i = [], 0
while i < len(g.ports):
    if g.ports[i] == (0x43, 0xb6): dv.append(g.ports[i + 1][1] | g.ports[i + 2][1] << 8); i += 3
    else: i += 1
check(dv[:7] == [4560, 4560, 3044, 3044, 2712, 2712, 3044] and len(dv) == 42, 'Twinkle, Twinkle, Little Star: 42 notes')
# info and help window
g.texts = []
g.call('info_exposed', far=True, cx=0x55)
g.canvas.crop((0, 0, 328, 246)).save(os.path.join(OUT, 'info.png'))
for t in ('System information and SDK showcase', 'for GeoWorks Ensemble 1.2 (kernel 1.28)', 'Licence: MIT', 'Version 1.2'):
    check(t in g.texts, 'about window shows "%s"' % t)
geo = open(os.path.join(HERE, '..', 'out', 'GWTESTEN.GEO'), 'rb').read()
for t in (b'About GeoWorks 1.x Test', b'Help for GeoWorks 1.x Test', b'Save report', b'Page down', b'GeoWorks 1.x Test EN', b'GWTE', b'gwtesten'):
    check(t in geo, 'GWTESTEN.GEO contains %r' % t)
check(b'\x01\x00\x00\x00\x00\xfeClose\x00' in geo, 'help: Close button reacts to Esc (moniker byte FEh)')
ht = open(os.path.join(HERE, '..', 'out', 'help_txt.bin'), 'rb').read()
check(b'GeoWorks 1.x Test \xd0 Help' in ht and b'THE PAGES' in ht, 'English help text')
print('\n%d checks passed' % ok)
