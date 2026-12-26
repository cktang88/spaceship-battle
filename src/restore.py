#!/usr/bin/env python3
"""Fetch the research archive from its publishers or check a local copy."""
import argparse
import hashlib
import shutil
from pathlib import Path
from tempfile import NamedTemporaryFile
from urllib.parse import urlparse
from urllib.request import Request, urlopen

ROOT = Path(__file__).resolve().parents[1]
RESEARCH = ROOT / 'research'

def manifest():
    files = {}
    for row in (RESEARCH / 'media.sha256').read_text().splitlines():
        digest, name = row.split('  ', 1)
        path = (ROOT / name).resolve()
        if not path.is_relative_to(RESEARCH):
            raise ValueError(name)
        files[path.name] = (path, digest)
    for row in (RESEARCH / 'downloads.tsv').read_text().splitlines():
        name, url = row.split('\t')
        if urlparse(url).scheme != 'https':
            raise ValueError(url)
        yield *files.pop(name), url
    if files:
        raise ValueError('Missing URL for ' + str(files))

def hash_file(path):
    with path.open('rb') as f:
        return hashlib.file_digest(f, 'sha256').hexdigest()

def restore(path, digest, url, check):
    if path.exists():
        if hash_file(path) != digest:
            raise ValueError(f'Local contents differ. Preserving {path.name}.')
        return 'verified'
    if check:
        raise FileNotFoundError(path)
    path.parent.mkdir(parents=True, exist_ok=True)
    req = Request(url, headers={'User-Agent':'Mozilla/5.0 (compatible, TARE research archive)'})
    tmp = None
    try:
        with NamedTemporaryFile(dir=path.parent, delete=False, suffix='.part') as target:
            tmp = Path(target.name)
            with urlopen(req, timeout=120) as source:
                shutil.copyfileobj(source, target, length=2**20)
        if hash_file(tmp) != digest:
            raise ValueError('The upstream file has changed. Check the publisher.')
        path.hardlink_to(tmp)
        return 'restored'
    finally:
        if tmp is not None:
            tmp.unlink(missing_ok=True)

def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--check',action='store_true',help='verify without contacting publishers')
    ap.add_argument('--render',action='store_true',help='only fetch inputs to the models and renderer')
    ap.add_argument('names',nargs='*',help='optional list of filenames')
    args = ap.parse_args()
    failures = 0
    permitted = {p.name for p, _, _ in manifest()}
    selected = set(args.names)
    if args.render:
        selected.update({'height.tif','albedo.jpg','stars.csv.gz','starmap.exr'})
    if selected - permitted:
        ap.error(f'Unknown inputs {selected - permitted}')
    for path, digest, url in manifest():
        if selected and path.name not in selected:
            continue
        try:
            print(restore(path,digest,url,args.check), path.relative_to(ROOT),flush=True)
        except (OSError,ValueError) as error:
            print('Error with', path.name, error, flush=True)
            failures += 1
    if failures:
        raise SystemExit('Failed to verify ' + str(failures) + ' files')

if __name__ == '__main__':
    main()
