"""Exercise the shell and persistent VFS across separate QEMU processes."""
import os
from pathlib import Path
import queue
import shutil
import struct
import subprocess
import tempfile
import threading
import time

ROOT = Path(__file__).resolve().parents[1]
QEMU = (os.environ.get('QEMU') or shutil.which('qemu-system-i386')
        or shutil.which('qemu-system-x86_64'))


class Guest:
    def __init__(self, disk):
        self.disk = disk

    def __enter__(self):
        self.output = queue.Queue()
        self.vm = subprocess.Popen(
            [QEMU, '-m', '64M', '-kernel', str(ROOT / 'build/mistios.elf'),
             '-drive', f'file={self.disk},format=raw,if=ide,index=0',
             '-display', 'none', '-serial', 'stdio', '-monitor', 'none', '-no-reboot'],
            stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
            bufsize=0,
        )
        threading.Thread(target=self.read, daemon=True).start()
        try:
            assert 'persistent IDE disk' in self.prompt(), 'Missing persistent disk'
        except BaseException:
            self.__exit__()
            raise
        return self

    def __exit__(self, *_):
        if self.vm.poll() is None:
            self.vm.terminate()
        try:
            self.vm.wait(timeout=5)
        except subprocess.TimeoutExpired:
            self.vm.kill()
            self.vm.wait()
        self.vm.stdin.close()
        self.vm.stdout.close()

    def read(self):
        for byte in iter(lambda: self.vm.stdout.read(1), b''):
            self.output.put(byte)

    def prompt(self):
        data = bytearray()
        deadline = time.monotonic() + 15
        while time.monotonic() < deadline:
            try:
                data.extend(self.output.get(timeout=0.15))
            except queue.Empty:
                continue
            if data.endswith(b'misti> '):
                return data.decode('ascii', errors='replace')
        raise AssertionError(f'Prompt missing: {data!r}')

    def send(self, command):
        for byte in (command + '\n').encode('ascii'):
            self.vm.stdin.write(bytes([byte]))
            time.sleep(0.015)

    def cmd(self, command, expected):
        self.send(command)
        result = self.prompt()
        assert expected in result, (command, result)
        return result

    def reboot(self):
        self.send('reboot')
        assert self.vm.wait(timeout=10) == 0


def run():
    if not QEMU:
        raise SystemExit('QEMU not found')
    with tempfile.TemporaryDirectory() as folder:
        disk = Path(folder) / 'data.img'
        with disk.open('wb') as image:
            image.truncate(1024 * 1024)
        payload = 'x' * 255
        with Guest(disk) as guest:
            guest.cmd('ab\t', 'MistiOS 1.0.0')
            guest.cmd('\x1b[A', 'MistiOS 1.0.0')
            guest.cmd('pwx\x1b[D\x1b[3~d', '\r\n/\r\n')
            guest.cmd('history', '\r\npwd\r\n')
            guest.cmd('mkdir /demo', 'Created')
            guest.cmd('cd demo', 'misti> ')
            guest.cmd('pwd', '\r\n/demo\r\n')
            guest.cmd('mkdir sub', 'Created')
            guest.cmd('write sub/large ' + payload, 'Written')
            guest.cmd('write sub/large ' + payload + 'y', 'Too long')
            guest.cmd('cat ./sub/large', '\r\n' + payload + '\r\n')
            guest.cmd('cp sub/large copy', 'Copied')
            guest.cmd('cd ../../', 'misti> ')
            guest.cmd('mv /demo /renamed', 'Moved')
            guest.cmd('ls /', '\r\nrenamed/\r\n')
            guest.cmd('mv /renamed /renamed/sub/loop', 'Invalid destination')
            guest.cmd('cat /renamed/sub/large', '\r\n' + payload + '\r\n')
            guest.cmd('rmdir /renamed', 'Directory not empty')
            guest.cmd('rm /renamed/copy', 'Removed')
            guest.reboot()
        print('PASS shell editing, command completion, history, paths and 255-character writes')
        with Guest(disk) as guest:
            guest.cmd('cat /renamed/sub/large', '\r\n' + payload + '\r\n')
            guest.cmd('cat /renamed/copy', 'File not found')
            guest.cmd('write /latest newest', 'Written')
            guest.reboot()
        print('PASS directory, file contents and deletion survive shutdown and restart')
        # Damage the newest snapshot and verify the last intact one can mount.
        with disk.open('r+b') as image:
            magic, generation, _, sectors = struct.unpack('<4I', image.read(16))
            image.seek((sectors + 1) * 512)
            other_magic, other_generation, _, _ = struct.unpack('<4I', image.read(16))
            assert magic == other_magic != 0
            start = (sectors + 1) * 512 if other_generation > generation else 0
            image.seek(start + 512)
            old = image.read(1)
            image.seek(start + 512)
            image.write(bytes([old[0] ^ 0x80]))
        with Guest(disk) as guest:
            guest.cmd('cat /latest', 'File not found')
            guest.cmd('cat /renamed/sub/large', '\r\n' + payload + '\r\n')
        print('PASS recover the previous snapshot when the newest data bank is damaged')


if __name__ == '__main__':
    run()
