import sys, os, numpy as np
from PIL import Image, ImageDraw
src = sys.argv[1]; out = sys.argv[2]
names = sorted(n[:-4] for n in os.listdir(src) if n.endswith('.bin') and n != 'cs_buffer.bin')
S = 128
sheet = Image.new('RGB', (S * 7, (S + 14) * ((len(names) + 6) // 7)), (40, 40, 40))
d = ImageDraw.Draw(sheet)
for k, n in enumerate(names):
    a = np.frombuffer(open(f'{src}/{n}.bin', 'rb').read(), np.uint8)
    side = int((a.size // 4) ** 0.5)
    im = Image.fromarray(a[:side * side * 4].reshape(side, side, 4)[:, :, :3]).resize((S, S), Image.NEAREST)
    x, y = (k % 7) * S, (k // 7) * (S + 14)
    sheet.paste(im, (x, y + 14)); d.text((x + 2, y + 1), n, fill=(255, 255, 255))
sheet.save(out)
