"""Monta a folha do showroom (sim/out_cars/showroom.png) com todos os carros
em 5 vistas (lado, 3/4 com faróis abertos, traseira freando, cima e os 3
níveis de detalhe), no tamanho do jogo ampliado 2x."""
import os, sys
from PIL import Image, ImageDraw

d = sys.argv[1] if len(sys.argv) > 1 else 'sim/out_cars'
VIEWS = ['lado', 'frente34', 'traseira', 'cima', 'lod']
LABEL = {'lado': 'lado', 'frente34': '3/4 farois', 'traseira': 'traseira freando', 'cima': 'cima',
         'lod': 'LOD 0 / 1 / 2'}
cars = [l.strip().split('|') for l in open(d + '/cars.txt') if l.strip()]
Z = 2
W, H = 240 * Z, 135 * Z
sheet = Image.new('RGB', (W * len(VIEWS) + 8 * (len(VIEWS) + 1), (H + 28) * len(cars) + 8), (8, 9, 14))
dr = ImageDraw.Draw(sheet)
for r, (tag, name, cls) in enumerate(cars):
    y = 8 + r * (H + 28)
    dr.text((8, y), f'{name}   classe {cls}', fill=(255, 214, 0))
    for k, v in enumerate(VIEWS):
        im = Image.open(f'{d}/{tag}_{v}.ppm').resize((W, H), Image.NEAREST)
        x = 8 + k * (W + 8)
        sheet.paste(im, (x, y + 18))
        dr.text((x + 4, y + 22), LABEL[v], fill=(200, 205, 220))
sheet.save(d + '/showroom.png')
print('wrote', d + '/showroom.png', len(cars), 'carros')
