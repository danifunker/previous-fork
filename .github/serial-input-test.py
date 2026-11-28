# Serial console with --scc-a-in stdin on Windows: stdin as an idle pipe and
# as a real console (ConPTY). Previous must reach the ROM prompt, answer "p"
# and quit on Ctrl-A x. Usage: python serial-input-test.py <previous.exe>
import os, subprocess, sys, threading, time

exe = os.path.abspath(sys.argv[1])
env = dict(os.environ, SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy')
with open('sc.cfg', 'w') as f:
    f.write('[Boot]\nbSerialConsole = TRUE\n')

def args(out):
    return [exe, '-c', 'sc.cfg', '--dialogs', 'off', '--sound', 'off', '--log-file', out + '.log',
            '--scc-a-in', 'stdin', '--scc-a-out', out, '--timeout', '30']

def wait_for(path, text, secs):
    end = time.time() + secs
    while time.time() < end:
        try:
            if text in open(path, 'rb').read():
                return True
        except OSError:
            pass
        time.sleep(0.2)
    return False

def run(name, start, write, alive, kill, status):
    out = name + '-serial.txt'
    if os.path.exists(out):
        os.remove(out)
    t0 = time.time()
    start(args(out))
    steps = []
    ok = wait_for(out, b'NeXT>', 20)
    steps.append('prompt %s' % ok)
    if ok:
        write(b'p\r')
        ok = wait_for(out, b'boot command', 10)
        steps.append('answer %s' % ok)
    if ok:
        write(b'\x01x')
        end = time.time() + 10
        while alive() and time.time() < end:
            time.sleep(0.2)
        ok = not alive() and status() == 0
        steps.append('quit %s' % ok)
    if alive():
        kill()
        steps.append('still running after %.0fs (--timeout 30 never fired)' % (time.time() - t0)
                     if time.time() - t0 > 35 else 'killed')
    print('%s: %s, %s' % (name, 'OK' if ok else 'FAILED', ', '.join(steps)))
    if not ok:
        for f in (out, out + '.log'):
            try:
                print('  %s: %r' % (f, open(f, 'rb').read()[-300:]))
            except OSError as e:
                print('  %s: %s' % (f, e))
    return ok

# stdin is a pipe that stays open without data
p = {}
def pipe_start(a): p['p'] = subprocess.Popen(a, stdin=subprocess.PIPE, stdout=subprocess.DEVNULL,
                                             stderr=subprocess.DEVNULL, env=env)
def pipe_write(b): p['p'].stdin.write(b); p['p'].stdin.flush()
ok1 = run('pipe', pipe_start, pipe_write, lambda: p['p'].poll() is None,
          lambda: p['p'].kill(), lambda: p['p'].returncode)

# stdin is a console (ConPTY); its output is drained so writes never stall
from winpty import PtyProcess
c = {}
def con_start(a):
    c['p'] = PtyProcess.spawn(subprocess.list2cmdline(a), env=env)
    def drain():
        while True:
            try:
                c['p'].read(4096)
            except Exception:
                return
    threading.Thread(target=drain, daemon=True).start()
def con_write(b): c['p'].write(b.decode())
ok2 = run('console', con_start, con_write, lambda: c['p'].isalive(),
          lambda: c['p'].terminate(force=True), lambda: c['p'].exitstatus)

sys.exit(0 if ok1 and ok2 else 1)
