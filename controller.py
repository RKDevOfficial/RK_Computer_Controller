"""Run manually on your own Windows PC; Ctrl+C stops all controls."""
import ctypes
from ctypes import wintypes
import getpass
import json
import sys
import time
import urllib.parse
import urllib.request
import urllib.error

URL = 'http://192.168.4.1'
KEYS = {'volume_up': 0xAF, 'volume_down': 0xAE, 'mute': 0xAD,
        'play_pause': 0xB3, 'next_track': 0xB0, 'previous_track': 0xB1,
        'next_slide': 0x22, 'previous_slide': 0x21}
# No shell execution, file access, or arbitrary key combinations.
opener = urllib.request.build_opener(urllib.request.ProxyHandler({}))


def post(path, pin, values):
    req = urllib.request.Request(URL + path,
        data=urllib.parse.urlencode(values).encode('ascii'),
        headers={'X-RK-PIN': pin}, method='POST')
    with opener.open(req, timeout=2) as response:
        return json.load(response)


def main():
    if sys.platform != 'win32':
        raise SystemExit('This controller is for Windows only.')
    pin = getpass.getpass('ESP32 pairing PIN: ').strip().upper()
    if len(pin) != 8 or any(c not in '0123456789ABCDEF' for c in pin):
        raise SystemExit('Enter the eight-character PIN from the serial monitor.')
    send_key = ctypes.windll.user32.keybd_event
    send_key.argtypes = [wintypes.BYTE, wintypes.BYTE, wintypes.DWORD, ctypes.c_size_t]
    send_key.restype = None
    print('Controller running. Ctrl+C to stop. Presentation keys affect the active window.')
    connected = False
    while True:
        try:
            job = post('/api/poll', pin, {})
            if not connected:
                print('Connected to ESP32.'); connected = True
            action = job.get('action')
            if action is not None:
                ok = False
                if action in KEYS:
                    try:
                        send_key(KEYS[action], 0, 1, 0)
                        send_key(KEYS[action], 0, 3, 0)
                        ok = True
                    except OSError:
                        pass
                print(action, 'key sent' if ok else 'rejected')
                post('/api/ack', pin, {'id': job['id'], 'ok': int(ok)})
            time.sleep(0.45)
        except urllib.error.HTTPError as exc:
            if exc.code == 401:
                raise SystemExit('Pairing PIN rejected. Restart with the current PIN.')
            if connected: print('HTTP error:', exc.code)
            connected = False; time.sleep(1)
        except (OSError, ValueError) as exc:
            if connected: print('Connection lost:', exc)
            connected = False; time.sleep(1)

if __name__ == '__main__':
    try:
        main()
    except KeyboardInterrupt:
        print('\nController stopped.')
