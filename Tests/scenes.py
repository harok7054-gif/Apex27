"""Build a local instrumented copy. No saved games, user input or network required.
From repository root: python Tests/scenes.py [--ref COMMIT]
Serve Tools/cache/scenes on localhost. ?bench=1 times real animation frames.
?batch=1 times batches with synchronous GPU readback. ?latency=1 fences every frame.
?audit=1 renders all 24 venues in all three light states. ?track=4&at=40 previews a round.
"""
from pathlib import Path
import argparse, subprocess
root=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser()
p.add_argument('--ref')
a=p.parse_args()
folder=root/'Tools/cache/scenes'
folder.mkdir(parents=True,exist_ok=True)
if a.ref:
    raw=subprocess.check_output(['git','show',a.ref+':docs/index.html'],cwd=str(root))
else:
    raw=(root/'docs/index.html').read_bytes()
src=raw.decode('utf8')
start=src.index('load();const render=graphics();events();')
stop=src.index(' loop(performance.now());',start)
driver=(root/'Tests/scenes.js').read_text(encoding='utf8')
name='before.html' if a.ref else 'index.html'
(folder/name).write_bytes((src[:start]+driver+src[stop+len(' loop(performance.now());'):]).encode('utf8'))
print('Created',name)
