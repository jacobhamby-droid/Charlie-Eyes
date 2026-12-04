# Charlie BLE protocol

Charlie advertises over Bluetooth Low Energy as **`Charlie-Eyes`** and exposes one service with one characteristic.

| Item | Value |
|---|---|
| Device name | `Charlie-Eyes` |
| Service UUID | `4fafc201-1fb5-459e-8fcc-c5c9c331914b` |
| Characteristic UUID | `beb5483e-36e1-4688-b7f5-ea07361b26a8` |
| Characteristic properties | read, write, notify |
| Encoding | UTF-8 text, max 31 bytes per write |

## App -> Charlie (write)

Write one command as plain text. Case-insensitive.

| Command | What happens |
|---|---|
| `love` (or `heart`) | Plays the love animation |
| `angry` | Plays the angry animation |
| `wink` (or `wink_l`) | Left wink |
| `wink_r` | Right wink |
| `sleep` | Starts falling asleep (no effect if already asleep) |
| `wake` | Wakes him up |
| `color:N` | Eye color preset, N = 0 to 7. Saved across power cycles |
| `vol:N` | Sound volume, N = 0 (mute) to 3 (high). Saved across power cycles |
| `status` | No action; Charlie replies with a status line |

## Charlie -> app (notify)

Subscribe to notifications on the characteristic (`startNotifications()`).

**Status line**, sent every 2 seconds while connected and right after every command:

```
S:joy,energy,annoy,love,color,vol,sleep
```

Example: `S:62,100,0,15,3,2,0`

| Field | Range | Meaning |
|---|---|---|
| joy | 0-100 | How happy he is |
| energy | 0-100 | How awake he is |
| annoy | 0-100 | How annoyed he is |
| love | 0-100 | How affectionate he is |
| color | 0-7 | Current eye color preset |
| vol | 0-3 | Current volume |
| sleep | 0 or 1 | 1 if asleep or falling asleep |

**Error line**, sent in reply to a command he did not understand or a value out of range: `E:unknown`

## Notes
- Web Bluetooth only works in Chrome or Edge (desktop and Android), over HTTPS, and the connect button must be tapped by the user. It does not work on iOS.
- The status line can be up to 23 characters. The firmware asks for a larger MTU (185), and Chrome on Android normally agrees. If a phone refuses, the last field may be cut off, so the app should tolerate a missing last field.
- Charlie accepts one connection at a time. If another device is already connected he will not show up in the picker until it disconnects.
- Pairing is not required, so anyone nearby using the app can control him.
