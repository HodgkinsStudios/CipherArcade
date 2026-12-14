"""Launch every supported game under isolated virtual X11 displays."""
import concurrent.futures
import os
import pathlib
import subprocess
import sys
import tempfile
import time

exe = pathlib.Path(sys.argv[1]).resolve()
base = pathlib.Path(sys.argv[2]).resolve()
games = dict(line.split('\t')[:2] for line in subprocess.check_output(
    [str(exe), '--list-games'], text=True).splitlines())


def group(items):
    results = []
    with tempfile.TemporaryDirectory(prefix='cipherarcade-gui-') as tmp:
        readfd, writefd = os.pipe()
        server = subprocess.Popen(['Xvfb', '-displayfd', str(writefd), '-screen', '0', '800x600x24'],
                                  pass_fds=(writefd,), stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        os.close(writefd)
        try:
            with os.fdopen(readfd) as f:
                display = ':' + f.readline().strip()
            if display == ':':
                raise RuntimeError('Xvfb failed to start')
            env = {**os.environ, 'DISPLAY': display, 'XDG_CONFIG_HOME': tmp+'/config',
                   'XDG_DATA_HOME': tmp+'/data'}
            for game, name in items:
                with tempfile.TemporaryFile(mode='w+t') as err:
                    p = subprocess.Popen([str(exe), str(base/(game+'.zip'))], env=env,
                                         stdout=subprocess.DEVNULL, stderr=err)
                    try:
                        found = False
                        deadline = time.monotonic() + 20
                        while time.monotonic() < deadline and p.poll() is None:
                            r = subprocess.run(['xwininfo', '-root', '-tree'], env=env,
                                               capture_output=True, text=True, timeout=5)
                            if 'CipherArcade - '+name+'"' in r.stdout:
                                found = True
                                break
                            time.sleep(.1)
                        time.sleep(.35)
                        ok = found and p.poll() is None
                        results.append(ok)
                        print(game, 'PASS' if ok else 'FAIL', flush=True)
                        if not ok:
                            err.seek(0)
                            print(err.read()[-1000:], file=sys.stderr, flush=True)
                    finally:
                        if p.poll() is None:
                            p.terminate()
                        try:
                            p.wait(timeout=3)
                        except subprocess.TimeoutExpired:
                            p.kill(); p.wait()
        finally:
            server.terminate(); server.wait()
    return results


items = list(games.items())
with concurrent.futures.ThreadPoolExecutor(max_workers=3) as pool:
    results = [ok for group_result in pool.map(group, [items[i::3] for i in range(3)]) for ok in group_result]
print(f'{sum(results)}/{len(games)} X11 startup PASS')
raise SystemExit(not (len(results) == len(games) and all(results)))
