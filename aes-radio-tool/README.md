# aes-radio-tool

A minimal, one-way encrypted remote-control workflow combining [`na4`](../na4) (AES + HMAC + base77 ASCII encoding) with [`51kt313t001`](../51kt313t001) (SiK telemetry radio serial utility) over standard Unix pipes.

Designed for sending authenticated commands (such as relay/gate triggers or LCD updates) from a macOS/Linux host to an embedded receiver (e.g., CH32V003) without needing a bidirectional ACK protocol.

---

## Building

Compile both single-file C tools directly with `gcc` or `clang` (works out of the box on macOS and Linux):

```sh
gcc -O2 -Wall ../na4/na4.c -o na4
gcc -O2 -Wall ../51kt313t001/51kt313t001.c -o 51kt313t001
```

---

## 1. Radio Configuration & Hardware Flow Control

`51kt313t001` only parses single-line AT replies (so multi-line commands like `ATI5` aren't used directly), though it prints diagnostic/status output to `stdout` by default when interacting with the radio.

Run the following once on each connected SiK radio to enable hardware `RTS`/`CTS` flow control, save to NVRAM, and reboot (`Ctrl-C` after `AT&W OK` once the radio resets):

```sh
./51kt313t001 /dev/tty.usbserial-D30H6JW9 ATS14=1 "AT&W" ATZ
```

Example output:
```text
ATS14=1 OK
AT&W OK
```

Other key `S`-registers to verify on both radios (configurable the same way with `ATSn=... "AT&W" ATZ`):
- `S6=0` (`MAVLINK=0`, raw transparent byte mode)
- `S11=100` (`DUTY_CYCLE=100`)
- `S12=0` (`LBT_RSSI=0`)
- `S14=1` (`RTSCTS=1`, hardware flow control enabled)
- `S4=2` *(optional: lowers TX power for close-range desk testing to avoid receiver saturation)*

*(Note: On macOS, `/dev/tty.usbserial-*` or `/dev/cu.usbserial-*` can be used; `51kt313t001` opens non-blocking and flushes with `tcdrain()` plus a 1-second tail delay so the USB-UART and SiK buffers drain cleanly before closing.)*

---

## 2. Verify the Raw Link

Start the receiver on the remote machine/port (`ATI` enters AT mode, `-r` returns to transparent data mode via `ATO`, and `-f` continuously prints incoming data to `stdout`):

```sh
./51kt313t001 /dev/tty.usbserial-RECEIVER ATI -r -f
```

On the transmitter, send the full 77-character `na4` alphabet (`0-9`, `A-Z`, `a-z`, and `(),-.<>@[]^_{}*`) to verify clean end-to-end delivery:

```sh
echo -ne "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz(),-.<>@[]^_{}*\n" \
  | ./51kt313t001 /dev/tty.usbserial-D30H6JW9 -r -
```

---

## 3. Send an Encrypted Command (`na4` -> `51kt313t001`)

`na4` reads the raw secret (exact byte count passed on the command line) immediately followed by the plaintext payload from `stdin`, avoiding delimiters and keeping the secret out of `ps` and shell history. Pipe the resulting base77 ciphertext into `51kt313t001` currently without any end-of-frame delimiter):

```sh
# Example: Send a string taken from the na4 examples (the first 4 characters treated as password)
echo -n "sex laxar i en laxask" | ./na4 -e -s 4 | ./51kt313t001 /dev/tty.usbserial-D30H6JW9 -r -
```

On a Unix test receiver, start the receiver before transmitting the data, prepend the same secret bytes on `stdin` before piping incoming frames from `-f` into `na4`, simply copy paste the output from `51kt313t001`

```sh
./51kt313t001 /dev/tty.usbserial-RECEIVER -r -f
```

Look for `+++`, remove that and use Control-C on the rest of the data. Then feed the secret and data into `na4` for decoding and decrypting:

```sh
echo -n "password-and-copy-pasted-data" | ./na4 -d -e -s 4
```

The above decoding of encrypted data seems to work perfectly fine, however setting up the radio and getting the S-parameters right make take a bit of time. As shown below the exit value of `na4` may be used to determine if decode was successful or not.

```sh
% echo -n "Y[H21Ub{m[JX5pMtLMR)@2WutiApsn_20a1XQgVp^D0Tt@.tip@p,G00fAacSnRC]D1F{KE_o6>d4n4Hku^eAr6Y" | ./na4 -d -e -s 1
error: secret mismatch
% echo $?
1
```

With encryption (and signature) enabled, when `na4` successfully decodes encrypted data we can simply assume all the data was transferred over the radio link as expected as well as the secret is matching.

---

## Embedded Receiver Parsing Rules (CH32V003)

Because `na4`'s 77-character alphabet deliberately excludes `+` (preventing any leaked `+++` guard sequences from colliding with payload data) and control characters:

- **Valid `na4` characters:** Append to the line buffer up to `MAX_FRAME_LEN`.
- **`\r` or `\n`:** End-of-frame marker — verify HMAC and decrypt the accumulated frame, then reset buffer length to `0`.
- **Any other byte (noise, framing error, `+`, or buffer overflow):** Immediately discard the current buffer (`len = 0`) and ignore incoming bytes until the next `\r` or `\n` resynchronizes the frame boundary.
- **Replay protection (optional/recommended):** Include a monotonic counter inside the encrypted payload and reject frames with `counter <= last_seen_counter`.

