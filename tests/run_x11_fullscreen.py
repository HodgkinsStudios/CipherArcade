"""Run the CP003 GUI tests on Xvfb with and without Openbox.
Usage: python3 tests/run_x11_fullscreen.py BUILD_DIR PACMAN_ZIP
Requires Xvfb, Openbox and libXtst.so.6 (test-only), not needed to run CipherArcade.
The temporary chooser returns a private ROM fixture path; no ROM is distributed.
"""
import os, pathlib, subprocess, sys, tempfile, time, shlex
build=pathlib.Path(sys.argv[1]).resolve(); rom=pathlib.Path(sys.argv[2]).resolve()
with tempfile.TemporaryDirectory(prefix='cipherarcade-x11-') as tmp:
    root=pathlib.Path(tmp); chooser=root/'zenity'
    chooser.write_text('#!/bin/sh\nprintf "%s\\n" '+shlex.quote(str(rom))+'\n');chooser.chmod(0o755)
    for wm in (False,True):
        with tempfile.TemporaryDirectory(dir=root) as conf:
            readfd,writefd=os.pipe()
            x=subprocess.Popen(['Xvfb','-displayfd',str(writefd),'-screen','0','1024x768x24'],pass_fds=(writefd,),stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL)
            os.close(writefd); window_manager=app=None
            try:
                with os.fdopen(readfd) as f: display=':'+f.readline().strip()
                env={**os.environ,'DISPLAY':display,'XDG_CONFIG_HOME':conf+'/config','XDG_DATA_HOME':conf+'/data','PATH':tmp+':'+os.environ['PATH']}
                if wm:
                    window_manager=subprocess.Popen(['openbox'],env=env,stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL);time.sleep(.6)
                app=subprocess.Popen([str(build/'CipherArcade')],env=env,stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL)
                subprocess.run([str(build/'X11Fullscreen'),'wm' if wm else 'bare','load'],env=env,check=True,timeout=45)
                app.wait(timeout=5)
                if app.returncode:raise RuntimeError(f'CipherArcade quit failed: {app.returncode}')
            finally:
                for proc in (app,window_manager,x):
                    if proc and proc.poll() is None:
                        proc.terminate()
                        try:proc.wait(timeout=5)
                        except subprocess.TimeoutExpired:proc.kill();proc.wait()
