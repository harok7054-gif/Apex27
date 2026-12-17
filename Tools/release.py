"""Build both web copies, regenerate the track guide and run tests. Never pushes."""
import subprocess
import sys
import os
from pathlib import Path
os.chdir(str(Path(__file__).resolve().parents[1]))
def run(*command):
    print(' '.join(command),flush=True)
    subprocess.run(command,check=True)
run(sys.executable,'Tools/routes.py')
run(sys.executable,'Tools/season.py')
run(sys.executable,'Tools/build.py')
run('node','Tests/player.js')
run('node','Tests/online.js')
run('node','Tests/graphics.js')
run('node','Tests/fullscreen.js')
run(sys.executable,'Tools/build.py','--test')
print('Web build and checks passed. Review git status, commit the source and both HTML files, then push main.')
