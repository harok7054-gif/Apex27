"""Render a sector chart for README from the same centre lines used by the game."""
import json
from pathlib import Path
from html import escape
data=Path(__file__).resolve().parents[1]/'Data'
rows=json.loads((data/'circuits.json').read_text(encoding='utf8'))
art=['<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 1080 1152" role="img" aria-labelledby="title">',
     '<title id="title">APEX 27 · 24 rounds, local dates and track sectors</title>',
     '<!-- '+(data/'CIRCUITS-LICENSE.txt').read_text(encoding='utf8')+' -->',
     '<rect width="1080" height="1152" rx="16" fill="#090f1c"/>',
     '<g font-family="Arial, sans-serif" fill="#f6f9ff">',
     '<path d="M28 62L54 22 M44 62L70 22 M60 62L86 22" stroke="#ff3549" stroke-width="8"/>',
     '<text x="102" y="56" font-weight="900" font-style="italic" font-size="40">APEX 27</text>',
     '<text x="309" y="53" font-size="19" font-weight="700" letter-spacing="3">2027   /   WORLD SERIES</text>']
palette=['#49d9fe','#c993ff','#ff6574']
for i,col in enumerate(palette):
    x=800+i*88
    art.append(f'<path d="M{x} 45h25" stroke="{col}" stroke-width="5"/><text x="{x+35}" y="51" font-size="17">S{i+1}</text>')
for i,r in enumerate(rows):
    p=r['cm']
    xs,ys=zip(*p)
    cx=(max(xs)+min(xs))*.5
    cy=(max(ys)+min(ys))*.5
    scale=min(194/(max(xs)-min(xs)),88/(max(ys)-min(ys)))
    points=[(127+(x-cx)*scale,83+(y-cy)*scale) for x,y in p]
    n=len(points)
    points.append(points[0])
    art.extend([f'<g transform="translate({18+263*(i%4)} {85+176*(i//4)})">',
        '<rect width="254" height="166" rx="9" fill="#131e30"/>',
        f'<text x="14" y="25" fill="#63eed4" font-size="15" font-weight="bold">{i+1:02}</text>',
        f'<text x="45" y="25" font-size="18" font-weight="bold">{escape(r["venue"])}</text>',
        f'<text x="239" y="25" text-anchor="end" font-size="14" fill="#b5c7dc">{r["local"][5:10].replace("-","/")}</text>'])
    cuts=[0]+[round(n*m/r['length']) for m in r['sector']]+[n]
    for j,col in enumerate(palette):
        indices=list(range(cuts[j],cuts[j+1],5))+[cuts[j+1]]
        path=' '.join('%.1f,%.1f'%points[k] for k in indices)
        art.append(f'<polyline points="{path}" stroke="{col}" fill="none" stroke-linecap="round" stroke-linejoin="round" stroke-width="3.2"/>')
    art.extend(['<circle cx="%.1f" cy="%.1f" r="3" fill="white"/>'%points[0],
       f'<text x="127" y="153" text-anchor="middle" font-size="14" fill="#b5c7dc">{r["length"]/1000:.3f} km</text>','</g>'])
art.append('</g></svg>')
(data/'season.svg').write_bytes(('\n'.join(art)+'\n').encode('utf8'))
