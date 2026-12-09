# RK Computer Controller V2

An offline wireless remote controller for Windows, powered by ESP32 and a Python companion. Control your own PC from a smartphone browser without an internet connection or additional Python packages.

## Features

- Audio: volume up, volume down, mute/unmute.
- Media: play/pause, previous track, next track (depends on the active media application).
- Presentations: previous and next slide in the active slideshow.
- Security: remote PC locking, Windows session status, pairing PIN, recent activity logs.
- Power: display off, optional sleep, restart and shutdown.
- Optional automatic locking after approximately 30 seconds without a paired browser heartbeat.
- Responsive browser dashboard and live PC connection status.

Remote unlocking and remote wake-up are not implemented.

## Architecture

```text
Smartphone browser <-- Wi-Fi / HTTP --> ESP32 <-- Wi-Fi / HTTP --> Windows Python controller
```

The ESP32 hosts the dashboard and queues predefined commands. The Python companion polls for commands and uses Windows APIs to execute them in the signed-in desktop session.

## Requirements

- ESP32 Dev Module and USB data cable.
- Windows PC with Python 3, VS Code and PlatformIO.
- Smartphone with a Wi-Fi connection and web browser.
- This setup uses PlatformIO installed in `D:\PlatformIO`, ESP32 on `COM3`, and project files in `D:\ESP32_Projects\RK_Computer_Controller`. Adjust these paths and ports for other installations.

## Project structure

```text
RK_Computer_Controller/
├── src/
│   ├── main.cpp
│   └── dashboard.h
├── controller.py
├── platformio.ini
├── .gitignore
└── README.md
```

## Installation and running the project

### Terminal 1 — ESP32 firmware and Serial Monitor

Open a PowerShell terminal in VS Code. Stop any existing Serial Monitor with Ctrl+C before uploading.

```powershell
cd "D:\ESP32_Projects\RK_Computer_Controller"
& "D:\PlatformIO\penv\Scripts\platformio.exe" run
& "D:\PlatformIO\penv\Scripts\platformio.exe" run -t upload
& "D:\PlatformIO\penv\Scripts\platformio.exe" device monitor
```

The monitor runs at 115200 baud. If startup output is missing, press the ESP32 EN button once. Look for `Pairing PIN:` followed by eight hexadecimal characters. Keep Terminal 1 open. Do not reset the ESP32 again after obtaining the PIN; resetting generates a new PIN.

### Connect both devices to the ESP32 network

| Setting | Value |
|---|---|
| Wi-Fi SSID | `RK_PC_Control` |
| Default lab Wi-Fi password | `ESP32Test123` |
| Dashboard | http://192.168.4.1 |

Connect both the Windows PC and smartphone to this Wi-Fi network. The network does not provide internet access. Change the default Wi-Fi password in `src/main.cpp` for private use before uploading; do not commit personal credentials.

### Terminal 2 — Windows Python controller

Open a **second PowerShell terminal**, leaving Terminal 1 running.

```powershell
cd "D:\ESP32_Projects\RK_Computer_Controller"
python controller.py --enable-power
```

At `ESP32 pairing PIN:`, type the actual eight-character PIN from Terminal 1 and press Enter. Input is hidden by design. Do not enter your Windows PIN or Wi-Fi password, and do not press Enter without typing the pairing PIN.

Expected output after successful connection:

```text
Controller running. Ctrl+C to stop. No remote unlocking.
Power controls: True | Auto-lock: False
Connected to ESP32.
```

Keep Terminal 2 running while using the dashboard. No administrator privileges or pip installation are required for normal controls.

### Pair the phone

1. Open http://192.168.4.1 in your phone's browser.
2. Enter the same current ESP32 pairing PIN and press Pair.
3. Confirm the PC is online and the Windows session is unlocked.
4. Test volume controls first, then media and presentation controls. Save open work before trying power controls.

### Controller options

Choose **one** command. Stop the existing controller with Ctrl+C before switching options.

| PowerShell command | Mode |
|---|---|
| `python controller.py` | Audio, media, presentations, lock and display off |
| `python controller.py --enable-power` | Normal controls plus sleep, restart and shutdown |
| `python controller.py --auto-lock` | Normal controls plus automatic locking |
| `python controller.py --enable-power --auto-lock` | All implemented options |

Auto-lock can trigger if the phone browser is closed, suspended, or loses network connectivity; it is not a physical proximity detector. Restarting Windows requires manually starting the companion again after login.

## Troubleshooting

- **IntelliSense error 1696:** Run the PlatformIO build first. If compilation succeeds, use `PlatformIO: Rebuild IntelliSense Index` from the VS Code command palette.
- **Pairing PIN rejected before connection:** Enter all eight hexadecimal characters displayed in Terminal 1. The terminal hides the input. Use the current PIN after any ESP32 restart.
- **Two connected devices but inactive controls:** The device counter only measures Wi-Fi connections. Both the browser and Python companion must authenticate, and Windows must report an unlocked session.
- **PC offline:** Confirm the Python controller is running. In another PowerShell terminal, test `ping 192.168.4.1`.
- **Windows session locked or unknown:** Unlock Windows locally. Commands remain disabled if the session query fails.
- **Power controls unavailable:** Restart the Python controller with `--enable-power`.
- **Sleep or display off does not work:** Windows privileges, hardware or power policy may affect these functions.

## Security and limitations

This is an educational project for your own devices on a trusted local network. The pairing PIN is transmitted over HTTP, not HTTPS; anyone who obtains it can request allowed commands. Do not expose the ESP32 to the internet. The dashboard's confirmation dialogs help prevent accidental power actions but are not an independent authentication boundary. Only fixed commands are supported; no arbitrary shell execution or Windows password storage. Unlock Windows using Windows Hello, your PIN or password locally. Recent activity logs are held in RAM. Power actions may interrupt communication or remove USB power from the ESP32. Stop the companion with Ctrl+C to disable remote commands.

## Testing status

The distributed V2 source passed Python and JavaScript syntax checks. Firmware compilation and physical Windows testing must be confirmed on the target computer. Pairing and remote actions should be tested before relying on them.
