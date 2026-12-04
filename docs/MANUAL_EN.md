# aprx, EA7JRS fork · Manual

Version 2.9.1+ea7jrs3 · © 2026 Manuel - EA7JRS · GPL-3.0 · *Español: [MANUAL_ES.md](MANUAL_ES.md)*

This manual covers what the fork adds. Everything else (interfaces, digipeater, filters, telemetry) is upstream aprx: `man 8 aprx` and [`doc/aprx-manual.pdf`](../doc/aprx-manual.pdf).

## 1. Install

See the [README](../README.md#install-on-debian-13). Once installed the service is running and the configuration is `/etc/aprx.conf`.

```bash
sudo systemctl status aprx
sudo tail -f /var/log/aprx/aprx.log
```

## 2. Minimal configuration

A receive-only iGate with a KISS TNC (for instance Dire Wolf on port 8001):

```
mycall  EA7XXX-10
myloc lat 3631.80N lon 00617.00W

<aprsis>
  passcode 12345
  server   rotate.aprs2.net
</aprsis>

<logging>
  pidfile /var/run/aprx.pid
  rflog   /var/log/aprx/aprx-rf.log
  aprxlog /var/log/aprx/aprx.log
  emergencylog /var/log/aprx/aprx-emergency.log
</logging>

<interface>
  tcp-device 127.0.0.1 8001 KISS
  callsign   $mycall
  tx-ok      false
</interface>

<beacon>
  cycle-size 20m
  beacon symbol "R&" $myloc comment "Receive-only iGate"
</beacon>
```

- The position is degrees and minutes with hundredths: `ddmm.mmN` and `dddmm.mmE` (three digits of degrees in the longitude).
- `rflog` is the log S.A.T.-APRS reads.
- The usual symbol is `R&` for a receive-only iGate, `I&` if it also transmits, and a digipeater one (`/#`, `L#`, `1#`) if it digipeats.

## 3. Check the configuration

```bash
aprx -C                      # /etc/aprx.conf
aprx -C -f other.conf
```

It opens no radio and no connection. It prints one line per finding, with the line number of the file, and exits with status 1 if there is any error (usable in a script).

| Level | What it looks at |
| :--- | :--- |
| **ERROR** | `mycall` missing, unchanged (N0CALL) or not valid. Passcode that does not belong to the callsign. `<aprsis>` without `server`. Beacon without a position, in the wrong format or with the example position. Symbol that is not two characters. Invalid beacon path (RELAY, TRACE, plain WIDE, more than 3 hops). `<digipeater>` without `transmitter`, without `<source>`, or with a transmitter whose interface has no `tx-ok true`. `viscous-delay` outside 0 to 9. |
| **WARNING** | Passcode -1 (the server does not accept what the station gates). No beacons. A path that loads the channel (WIDE1-1 on a fixed station, WIDEn-N with n above 2). `cycle-size` under 10 minutes. `heartbeat-timeout 0`. `maxreq` above 3. Letters in the SSID. No `<interface>`. |
| **NOTE** | No `rflog`. A symbol that is not the usual one for a digipeater or an iGate. |

It does not replace the syntax check aprx does at start-up (`aprx -d` shows it): it adds to it. It does not know the frequency of the radio, so it does not look at the band plan.

## 4. Session with the APRS-IS servers

When connecting, the server answers the login. In `/var/log/aprx/aprx.log`:

```
CONNECT APRSIS rotate.aprs2.net:14580
LOGIN APRSIS rotate.aprs2.net:14580 verified as EA7XXX-10
```

If it says `UNVERIFIED`, the passcode does not belong to the callsign: the server keeps the connection but **drops everything the station gates**. `aprx -C` warns about this before starting.

When the connection drops, aprx retries after 5 s, and if it keeps failing it waits 10, 20, 40… up to 5 minutes between attempts. A verified login puts the wait back to 5 s. If the server stops sending data for `heartbeat-timeout` (120 s by default), aprx closes and reconnects.

## 5. Mic-E emergencies

A Mic-E packet with the "Emergency" status heard on the radio always leaves a line in the aprx log:

```
EMERGENCY Mic-E from EA7XXX-9 heard on EA7XXX-10
```

With `emergencylog` in `<logging>` it also writes the time, the interface, the station and the whole frame to that file. To keep it short, each station is noted at most once every 10 minutes. What comes from APRS-IS does not count: only what is heard on the radio.

Another program can watch that file (`tail -F`) to raise whatever alert is needed.

## 6. Common problems

| Symptom | What to look at |
| :--- | :--- |
| The station does not show on aprs.fi | `aprx -C`. In the log, `UNVERIFIED` = passcode; no `CONNECT` = network or server. |
| aprx does not start | `aprx -d -f /etc/aprx.conf` shows the syntax error and its line. |
| S.A.T.-APRS sees no traffic | `rflog` is missing in `<logging>`. |
| apt puts Debian's aprx back | `sudo apt-mark hold aprx`. |
| It does not digipeat | The interface of the `transmitter` needs `tx-ok true`. |

## 7. Tests

`make check` builds and runs the tests of what the fork adds (`ea7ext.c`, 66 checks). No radio or network needed. The repository's CI runs them on Debian 13 and builds the package.
