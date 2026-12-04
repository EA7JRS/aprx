# aprx · fork EA7JRS

![license](https://img.shields.io/badge/license-GPL--3.0-blue) ![platform](https://img.shields.io/badge/platform-Debian%2013-lightgrey) [![Donate · PayPal.me](https://img.shields.io/badge/Donate-paypal.me%2Fea7jrs-0070E0?logo=paypal&logoColor=white)](https://paypal.me/ea7jrs)

© 2026 Manuel - EA7JRS · *English below*

**aprx** es un iGate y digipeater APRS para Linux de Matti Aarnio (OH2MQK) y Kenneth Finnegan (W6KWF). Este fork lo mantiene compilable e instalable en **Debian 13 (Trixie)**, le añade unas pocas mejoras tomadas del [iGate APRS LoRa+](https://github.com/EA7JRS/APRS-LoRa-Plus-I-Gateway) y es el aprx que usa [S.A.T.-APRS](https://github.com/EA7JRS/sat-aprs).

Versión actual: `2.9.1+ea7jrs3` (mayor que la `2.9.1-1` de Debian, así que la sustituye).

> **Estado.** Compila y pasa sus pruebas; lo nuevo de la `ea7jrs3` se ha ejecutado contra un servidor APRS-IS y un TNC simulados, **no contra un servidor real ni con radio**.

## Qué cambia respecto al original

| Cambio | Para qué |
| :--- | :--- |
| **Sesión APRS-IS más estricta** | Lee la respuesta `# logresp` del servidor y deja en el registro si entró *verified* o no (sin verificar, el servidor descarta todo lo que la estación pasa). Reconexión con espera creciente, de 5 s a 5 min, en vez de cada 10 s. |
| **Comprobador de configuración** | `aprx -C` revisa `aprx.conf` sin abrir radio ni red: indicativo, passcode, balizas (posición, símbolo, ruta), digipeater y registros. |
| **Emergencias Mic-E** | Un paquete Mic-E con estado «Emergency» oído por radio queda en el registro de aprx y en un archivo propio (`emergencylog`). |
| Compila con GCC 10 a 14 | Variables globales declaradas `extern` y prototipo ISO de `aprx_cfmakeraw()`. |
| `kiss.c` original | Una versión anterior del fork estropeaba las tramas AX.25 binarias y no enlazaba. |
| Paquete Debian moderno | `debhelper` 13; arranca al instalarlo, como el paquete de Debian al que sustituye. |

## Documentación

- **[Manual del fork](docs/MANUAL_ES.md)**: instalación, comprobador, emergencias, sesión APRS-IS y problemas habituales.
- [Notas de la versión 2.9.1+ea7jrs3](docs/releases/RELEASE_2.9.1+ea7jrs3.md) · [`ChangeLog`](ChangeLog)
- aprx original: [`README`](README), [`INSTALL`](INSTALL), [`doc/aprx-manual.pdf`](doc/aprx-manual.pdf) y `man 8 aprx`.

## Instalación en Debian 13

**Con el paquete de la release** (amd64): descárguelo de [Releases](https://github.com/EA7JRS/aprx/releases) y

```bash
sudo dpkg -i aprx_2.9.1+ea7jrs3_amd64.deb
sudo apt-mark hold aprx          # que apt no lo cambie por el de Debian
```

**Con S.A.T.-APRS**:

```bash
cd /opt/sat-aprs
sudo sh tools/instalar-aprx.sh
```

**Compilándolo**:

```bash
sudo apt install -y git build-essential dpkg-dev debhelper fakeroot
git clone https://github.com/EA7JRS/aprx.git && cd aprx
./configure && make make-deb
sudo dpkg -i ../aprx_2.9.1+ea7jrs3_*.deb
sudo apt-mark hold aprx
```

Después:

```bash
sudo nano /etc/aprx.conf
aprx -C                          # revisa la configuración
sudo systemctl restart aprx
```

## Licencia

El fork en conjunto se distribuye bajo la **GNU GPL versión 3 o posterior**: vea [`LICENSE`](LICENSE). Los archivos que añade (`ea7ext.c`, `ea7ext.h`, `tests/`) son GPL-3.0-or-later.

El código original de aprx es de Matti Aarnio y Kenneth Finnegan y **conserva su licencia BSD de tres cláusulas** y sus avisos de copyright: vea [`LICENSE.BSD`](LICENSE.BSD). La BSD permite redistribuirlo dentro de una obra GPL siempre que esos avisos se mantengan.

## Donativos

Si le resulta útil: [paypal.me/ea7jrs](https://paypal.me/ea7jrs).

---

# aprx · EA7JRS fork

**aprx** is an APRS iGate and digipeater for Linux by Matti Aarnio (OH2MQK) and Kenneth Finnegan (W6KWF). This fork keeps it building and installing on **Debian 13 (Trixie)**, adds a few improvements taken from the [APRS LoRa+ iGate](https://github.com/EA7JRS/APRS-LoRa-Plus-I-Gateway), and is the aprx used by [S.A.T.-APRS](https://github.com/EA7JRS/sat-aprs).

Current version: `2.9.1+ea7jrs3`.

> **Status.** It builds and passes its tests; what is new in `ea7jrs3` was run against a simulated APRS-IS server and TNC, **not against a real server or with a radio**.

## What changes

| Change | What for |
| :--- | :--- |
| **Stricter APRS-IS session** | Reads the server's `# logresp` answer and logs whether the login was *verified* (if not, the server drops everything the station gates). Reconnection backs off from 5 s to 5 min instead of every 10 s. |
| **Configuration checker** | `aprx -C` checks `aprx.conf` without opening a radio or the network: callsign, passcode, beacons (position, symbol, path), digipeater and logs. |
| **Mic-E emergencies** | A Mic-E packet with the "Emergency" status heard on the radio goes to the aprx log and to its own file (`emergencylog`). |
| Builds with GCC 10 to 14 | Globals declared `extern`, ISO prototype for `aprx_cfmakeraw()`. |
| Upstream `kiss.c` | An earlier version of the fork broke binary AX.25 frames and did not link. |
| Modern Debian package | `debhelper` 13; starts once installed, like the Debian package it replaces. |

## Documentation

- **[Manual of the fork](docs/MANUAL_EN.md)** · [Release notes 2.9.1+ea7jrs3](docs/releases/RELEASE_2.9.1+ea7jrs3.md) · [`ChangeLog`](ChangeLog)
- Upstream aprx: [`README`](README), [`INSTALL`](INSTALL), [`doc/aprx-manual.pdf`](doc/aprx-manual.pdf) and `man 8 aprx`.

## Install on Debian 13

Download the `.deb` from [Releases](https://github.com/EA7JRS/aprx/releases) and `sudo dpkg -i aprx_2.9.1+ea7jrs3_amd64.deb`, or build it:

```bash
sudo apt install -y git build-essential dpkg-dev debhelper fakeroot
git clone https://github.com/EA7JRS/aprx.git && cd aprx
./configure && make make-deb
sudo dpkg -i ../aprx_2.9.1+ea7jrs3_*.deb
sudo apt-mark hold aprx          # keep apt from replacing it with Debian's
aprx -C                          # check /etc/aprx.conf
```

## Licence

The fork as a whole is distributed under the **GNU GPL version 3 or later**: see [`LICENSE`](LICENSE). The files it adds (`ea7ext.c`, `ea7ext.h`, `tests/`) are GPL-3.0-or-later.

The original aprx code belongs to Matti Aarnio and Kenneth Finnegan and **keeps its 3-clause BSD licence** and copyright notices: see [`LICENSE.BSD`](LICENSE.BSD).

## Donations

If you find it useful: [paypal.me/ea7jrs](https://paypal.me/ea7jrs).
