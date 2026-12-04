# Prompt to paste into Lovable

Copy everything below the line into a new Lovable project.

---

Build a mobile-first installable PWA called "Charlie" that controls a small desk-companion device over Bluetooth Low Energy using the Web Bluetooth API. No backend and no login. Everything runs in the browser.

## Device contract

- Scan filter: device name `Charlie-Eyes` (use `filters: [{ name: 'Charlie-Eyes' }]`).
- Service UUID: `4fafc201-1fb5-459e-8fcc-c5c9c331914b`. List it in `optionalServices`.
- Characteristic UUID: `beb5483e-36e1-4688-b7f5-ea07361b26a8` (read, write, notify).
- Send commands by writing UTF-8 text to the characteristic with `writeValue` (the plain `writeValue` call, not a custom wrapper).
- After connecting, call `startNotifications()` and listen for `characteristicvaluechanged`.

Commands (text, case-insensitive):
- `love`, `angry`, `wink`, `wink_r`
- `sleep`, `wake`
- `color:N` where N is 0 to 7 (eye color preset)
- `vol:N` where N is 0 (mute) to 3 (high)
- `status` (asks for a status line)

Notifications from the device:
- Status line: `S:joy,energy,annoy,love,color,vol,sleep`, for example `S:62,100,0,15,3,2,0`. joy, energy, annoy and love are 0 to 100. color is 0 to 7. vol is 0 to 3. sleep is 0 or 1. It arrives every 2 seconds and after each command. Parse it defensively: the last field can be missing if the notification was truncated.
- Error line: `E:unknown` after a command the device did not understand.

## Screens

One screen, big touch targets, dark theme, playful.
1. **Connection card** at the top: a "Connect to Charlie" button, a status pill (Disconnected, Connecting, Connected), and a Disconnect button when connected. The device picker must open from a real button tap, because browsers require a user gesture.
2. **Mood panel** (shown when connected): four small meters for joy, energy, annoyed and love, updated live from the status line. Show "Asleep" when sleep is 1.
3. **Actions grid**: buttons for Love, Angry, Wink left, Wink right, Sleep, Wake.
4. **Eye color**: 8 round swatches (index 0 to 7). The selected one, taken from the status line, has a ring. Tapping one sends `color:N`. Use any 8 distinct colors; label them by index if unsure.
5. **Volume**: a 4-step control (Mute, Low, Medium, High) that sends `vol:N` and reflects the status line.

## Behavior and robustness

- If `navigator.bluetooth` is missing, show a clear message: "Bluetooth control needs Chrome or Edge on Android or desktop. It does not work on iPhone."
- Handle `gattserverdisconnected`: update the pill, show a Reconnect button that reuses the last chosen device without reopening the picker when possible, and stop all timers.
- Queue writes so only one `writeValue` is in flight at a time. Ignore a button press while a write is pending, and show a brief toast if a write fails.
- Disable all action controls when not connected.
- Never assume the connection exists on page load. Do not try to auto-connect.

## PWA

- Add a web app manifest (name "Charlie", short name "Charlie", standalone display, dark theme color, icons) and a service worker so it is installable, using vite-plugin-pwa if available.
- The app shell should load offline. It is fine that Bluetooth features need the device nearby.

Keep the code in a small number of files: a `useCharlieBle` hook that owns the connection, parsing and write queue, and plain components for the UI.

---

## Testing notes (for you, not for Lovable)

- Test on the **published** Lovable URL, or the installed PWA, not the editor preview. The preview runs inside an iframe, which usually blocks Web Bluetooth.
- Use Chrome or Edge on Android, or Chrome on a desktop. Not iPhone.
- First test the firmware with `charlie-ble.html` (open it in Chrome). If that works, the app only has to match it.
