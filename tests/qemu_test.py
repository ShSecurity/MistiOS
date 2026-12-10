"""Integration tests: launches actual MistiOS with QEMU and checks serial output."""
import os, pathlib, shutil, subprocess, threading, queue, time, re, sys
root=pathlib.Path(__file__).resolve().parents[1]
qemu=os.environ.get('QEMU') or shutil.which('qemu-system-i386') or shutil.which('qemu-system-x86_64')
if not qemu:
    sys.exit('BLOCKED: QEMU not installed. Install QEMU and rerun.')
p=subprocess.Popen([qemu,'-m','64M','-kernel',str(root/'build/mistios.elf'),'-display','none','-serial','stdio','-monitor','none','-no-reboot'],stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,bufsize=0)
q=queue.Queue(); transcript=bytearray(); outcomes=[]
def reader():
    while True:
        b=p.stdout.read(1)
        if not b: break
        q.put(b)
threading.Thread(target=reader,daemon=True).start()
def expect(token,timeout=15):
    data=bytearray(); deadline=time.monotonic()+timeout; token=token.encode()
    while time.monotonic()<deadline:
        try:b=q.get(timeout=max(0.01,min(.2,deadline-time.monotonic())))
        except queue.Empty:continue
        data+=b; transcript.extend(b)
        if token in data:return data.decode(errors='replace')
    raise AssertionError(f'Expected {token!r}; received {data[-1000:]!r}')
def cmd(s,expected=None):
    for c in s+'\n':
        p.stdin.write(c.encode());p.stdin.flush();time.sleep(.018)
    data=expect('misti:/> ')
    if expected is not None:assert expected in data,(s,expected,data)
    print('PASS',s,flush=True);outcomes.append(s);return data
def pause(t=1):time.sleep(t)
try:
    expect('misti:/> ');print('PASS boot',flush=True)
    cmd('help','SYSTEM:');cmd('selftest','SELFTEST 3/3')
    cmd('alloc','slot=0');cmd('pages','0x01000000');cmd('free 0','Freed');cmd('free 0','Invalid slot')
    cmd('write nota hola misti','Written');cmd('cat nota','hola misti');cmd('ls','nota');cmd('rm nota','Removed');cmd('cat nota','File not found')
    cmd('sched rr','RR');data=cmd('spawn demo 500 2','PID ');pid=int(re.search(r'PID (\d+)',data).group(1))
    cmd(f'pause {pid}','PAUSED');cmd(f'ps','PAUSED');cmd(f'resume {pid}','READY');data=cmd(f'thread {pid}','TID ');tid=int(re.search(r'TID (\d+)',data).group(1))
    group1=cmd(f'group {pid}','page');group2=cmd(f'group {tid}','page');assert re.search(r'page (0x\w+)',group1).group(1)==re.search(r'page (0x\w+)',group2).group(1)
    cmd(f'kill {tid}','Killed');cmd(f'kill {pid}','Killed')
    for policy in ('rr','fcfs','sjf','prio'):
        cmd('sched '+policy,policy.upper());cmd('bench','Benchmark started');pause(4.5);data=cmd('ps','bench-mid');assert all('DEAD' in x for x in data.splitlines() if 'bench-' in x),data;cmd('metrics','TURNAROUND')
    cmd('sched rr','RR');cmd('syncdemo','counter expected 20');pause(2);cmd('counter','counter=20')
    cmd('deadlock','experiment started');pause(1);cmd('detect','DEADLOCK PID');cmd('recover','Victim terminated');pause(.5);cmd('detect','No deadlock')
    cmd('top','switches=');cmd('uptime','seconds');cmd('theme amber','Theme updated');cmd('log','EXIT PID');cmd('mem','frames 0/64')
    print('PASS all integration checks')
finally:
    p.terminate()
    try:p.wait(timeout=4)
    except subprocess.TimeoutExpired:p.kill();p.wait()
    (root/'tests'/'qemu_transcript.txt').write_bytes(transcript)
