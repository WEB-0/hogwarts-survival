"""Extract just the shared 4.3 game resources. Never execute anything from the ZIP."""
import argparse
import hashlib
from pathlib import Path
import shutil
import subprocess
from tempfile import TemporaryDirectory
import zipfile

URL = ("https://github.com/WEB-0/hogwarts-survival/releases/download/"
       "v4.3.0-mac/Hogwarts-Survival-4.3-macOS-arm64-local.zip")
SHA256 = "058868f0c52e1ab7ebee3da6eedfc90befc7c8c8b0da7b23f028fdeb06c4ec2c"
DATA = Path(__file__).resolve().parent / 'data'
NAMES = ('base', 'bump', 'day.sky', 'spires', 'lake.pcm', 'Nocturne.wav', 'drain.pcm')


def digest(file):
    h = hashlib.sha256()
    with file.open('rb') as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b''):
            h.update(chunk)
    return h.hexdigest()


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('zip', type=Path, nargs='?', help='Use an existing release ZIP offline')
    args = p.parse_args()
    DATA.mkdir(exist_ok=True)
    if all((DATA / name).is_file() for name in NAMES) and not args.zip:
        print('All seven resources already exist in', DATA)
        return
    with TemporaryDirectory(dir=DATA) as tmp:
        stage = Path(tmp)
        archive = args.zip or stage / 'release.zip'
        if not args.zip:
            subprocess.run(['curl', '--fail', '--location', '--proto', '=https',
                            '--retry', '2', '--output', str(archive), URL], check=True)
        if digest(archive) != SHA256:
            raise SystemExit('Unexpected ZIP checksum. No resources were installed.')
        with zipfile.ZipFile(archive) as bundle:
            for name in NAMES:
                # The bundle name can use different Unicode normalizations.
                member, = [s for s in bundle.namelist()
                           if s.endswith('.app/Contents/Resources/' + name)
                           and not s.startswith('__MACOSX/')]
                with bundle.open(member) as source, (stage / name).open('wb') as dest:
                    shutil.copyfileobj(source, dest)
        for name in NAMES:
            target = DATA / name
            if target.exists():
                if digest(target) != digest(stage / name):
                    raise SystemExit(f'Keeping modified {target}. Move it aside to restore 4.3.')
        for name in NAMES:
            if not (DATA / name).exists():
                (stage / name).rename(DATA / name)
        print('Verified 4.3 resources in', DATA)


if __name__ == '__main__':
    main()
