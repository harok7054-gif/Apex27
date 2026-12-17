from pathlib import Path
import base64, subprocess, os, sys, shutil
root=Path(__file__).resolve().parents[1]
os.chdir(str(root))
cache=root/'Tools/cache'
cache.mkdir(exist_ok=True,parents=True)
zig=os.getenv('ZIG') or shutil.which('zig') or str(cache/'buildtools/ziglang/zig.exe')
env=dict(os.environ,ZIG_GLOBAL_CACHE_DIR=str(cache/'zig-global'),ZIG_LOCAL_CACHE_DIR=str(cache/'zig-local'))
def compile_wasm(src,output):
    args=[zig,'c++','-target','wasm32-freestanding','-nostdlib','-ffreestanding','-fno-exceptions',
        '-fno-rtti','-fno-threadsafe-statics','-std=c++17','-O3','-Wall','-Wextra','-Werror',
        '-fvisibility=default','-I','Source/Apex27/Core','-I','Tools','-c',src,'-o',str(cache/'temp.o')]
    subprocess.run(args,env=env,check=True)
    subprocess.run([zig,'wasm-ld','--no-entry','--export=__wasm_call_ctors','--export-dynamic','--export-memory','--allow-undefined',
        '-z','stack-size=524288',str(cache/'temp.o'),'-o',str(cache/output)],env=env,check=True)
if '--test' in sys.argv:
    compile_wasm('Tests/drive.cpp','test.wasm')
    subprocess.run(['node','Tests/drive.js'],check=True)
else:
    compile_wasm('Tools/Web.cpp','apex.wasm')
    template=Path('Tools/Player.html').read_text(encoding='utf8')
    js=Path('Tools/Player.js').read_text(encoding='utf8')
    bits=base64.b64encode((cache/'apex.wasm').read_bytes()).decode()
    license_text=Path('Data/CIRCUITS-LICENSE.txt').read_text(encoding='utf8')
    def source(path):
        return (root/'Tools'/path).read_text(encoding='utf8')
    js=js.replace('/*ROOM*/',source('Room.js')).replace('/*ONLINE*/',source('Online.js'))
    js=js.replace('/*PANEL*/',source('ScenePanel.js')).replace('/*RENDER*/',source('Render.js'))
    js=js.replace('/*FULLSCREEN*/',source('Fullscreen.js'))
    for tag,name in [('FINISH','Finish.frag'),('SKY','Sky.frag'),('GRAIN','Grain.frag'),
                     ('POST','Post.frag'),('WORLD','World.vert'),('SPARKS','Sparks.vert'),('AIR','Air.glsl')]:
        js=js.replace('/*'+tag+'*/',source(name))
    template=template.replace('/*SCENE_TOOLS*/',source('ScenePanel.html'))
    peer=source('vendor/peerjs-1.5.5.min.js').split('//# sourceMappingURL=')[0]
    html=template.replace('/*PLAYER*/',js).replace('WASM_DATA',bits).replace('MIT_LICENSE',license_text)
    html=html.replace('/*LOBBY*/',source('Lobby.html')).replace('/*PEERJS*/',peer)
    html=html.replace('PEER_LICENSE',source('vendor/PEERJS-LICENSE.txt'))
    for target in ['Play/Apex27.html','docs/index.html']:
        Path(target).parent.mkdir(exist_ok=True)
        Path(target).write_bytes(html.encode('utf8'))
