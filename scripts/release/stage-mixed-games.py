"""Combine Linux authoritative builds and Windows graphical builds, never overwrite a version."""
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile
from uuid import UUID

ROOT = Path(__file__).resolve().parents[2]
PACKAGES = ROOT / 'packages'
GAMES = ROOT / 'src/games'
SLUGS = ('pong', 'snake', 'maze', 'escape')


def digest(path):
    with path.open('rb') as f:
        return hashlib.file_digest(f, 'sha256').hexdigest()


def copy_dlls(binary, target, seen):
    output = subprocess.check_output(['objdump', '-p', str(binary)], text=True, errors='replace')
    prefix = os.environ.get('MINGW_PREFIX', '/mingw64')
    bin_dir = Path(subprocess.check_output(['cygpath', '-w', prefix + '/bin'], text=True).strip())
    for name in re.findall(r'DLL Name:\s*([^\r\n]+)', output):
        name = name.strip()
        if name.lower() in seen:
            continue
        seen.add(name.lower())
        source = bin_dir / name
        if source.is_file():
            dest = target / name
            shutil.copy2(source, dest)
            copy_dlls(dest, target, seen)
        elif not (Path(os.environ.get('WINDIR', r'C:\Windows')) / 'System32' / name).is_file() and not name.lower().startswith(('api-ms-win-', 'ext-ms-win-')):
            raise FileNotFoundError(f'Unresolved runtime DLL: {name}')


def stage(slug):
    source = GAMES / slug
    manifest = json.loads((source / 'game.json').read_text(encoding='utf-8'))
    game, world, version = manifest['game_id'], manifest['world_id'], manifest['game_version']
    if any(str(UUID(x)) != x or UUID(x).version != 4 for x in (game, world)) or not re.fullmatch(r'[A-Za-z0-9][A-Za-z0-9._-]{0,63}', version):
        raise ValueError('Invalid game metadata')
    target = PACKAGES / game / version
    if target.exists():
        raise FileExistsError(f'Package exists, refusing to overwrite: {target}')
    target.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=target.parent) as tmp:
        package = Path(tmp) / 'package'
        client = package / 'client'; server = package / 'server'
        (client / 'assets').mkdir(parents=True); server.mkdir()
        exe = client / 'game_client.exe'
        linux = server / 'game_server'
        shutil.copy2(GAMES / 'build' / f'{slug}-view.exe', exe)
        shutil.copy2(PACKAGES / '.native-build' / f'{slug}-server', linux)
        with exe.open('rb') as f:
            if f.read(2) != b'MZ': raise ValueError('Expected Windows PE client')
        with linux.open('rb') as f:
            if f.read(4) != b'\x7fELF': raise ValueError('Expected Linux ELF server')
        copy_dlls(exe, client, set())
        if slug == 'escape':
            shutil.copytree(source / 'assets/Modelos', client / 'assets/Modelos')
            shutil.copytree(source / 'assets/Configuracion', server / 'assets/Configuracion')
        else:
            (client / 'assets/README.txt').write_text('No external assets.\n', encoding='utf-8')
        manifest.update(client_entry='client/game_client.exe', assets_dir='client/assets', client_sha256=digest(exe))
        (package / 'manifest.json').write_text(json.dumps(manifest, indent=2) + '\n', encoding='utf-8')
        shutil.copy2(source / 'scene.json', package / 'scene.json')
        package.rename(target)
    print(f'STAGED {slug}: {target}')


if __name__ == '__main__':
    if os.name != 'nt': raise SystemExit('Use native Windows Python inside MSYS2 MINGW64')
    for slug in SLUGS: stage(slug)
    print('MIXED_GAMES_OK')
