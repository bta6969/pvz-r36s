"""contact.py <carpeta> <salida.png> [cols]: hoja de contacto de los PNG (miniaturas 320x240 con numero)."""
import sys, glob, os
from PIL import Image, ImageDraw
fs = sorted(glob.glob(os.path.join(sys.argv[1], '*.png')))
cols = int(sys.argv[3]) if len(sys.argv) > 3 else 5
W, H = 256, 192
rows = (len(fs) + cols - 1) // cols
sheet = Image.new('RGB', (cols * W, rows * H))
for i, f in enumerate(fs):
    im = Image.open(f).convert('RGB').resize((W, H))
    ImageDraw.Draw(im).text((3, 3), os.path.basename(f)[11:17], fill=(255, 0, 0))
    sheet.paste(im, ((i % cols) * W, (i // cols) * H))
sheet.save(sys.argv[2]); print(len(fs), sheet.size)
