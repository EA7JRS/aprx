# aprx 2.9.1+ea7jrs3

Fork EA7JRS de aprx para Debian 13. Añade a la `ea7jrs2` tres mejoras tomadas del iGate APRS LoRa+ y pasa el fork a GPL-3.

- **Sesión APRS-IS**: aprx lee la respuesta `# logresp` del servidor y anota si el login entró *verified* o *UNVERIFIED*. Reconexión con espera de 5 s a 5 min en vez de 10 s fijos.
- **Comprobador de configuración**: `aprx -C [-f aprx.conf]` revisa el archivo sin abrir radio ni red y termina con estado 1 si hay errores.
- **Emergencias Mic-E**: los paquetes con estado «Emergency» oídos por radio quedan en el registro y en el archivo `emergencylog` de `<logging>`.
- **Corrección**: con `-L`, las líneas recibidas del servidor se usaban como formato de `printf`; ahora se escriben como datos.
- **Licencia**: el fork en conjunto, GPL-3.0-or-later (`LICENSE`); el código original de aprx conserva su BSD de tres cláusulas (`LICENSE.BSD`).
- **Paquete**: la CI construye el `.deb` en Debian 13 (amd64) y lo adjunta a la release.

Instalar: `sudo dpkg -i aprx_2.9.1+ea7jrs3_amd64.deb && sudo apt-mark hold aprx`. La configuración de `/etc/aprx.conf` se conserva.

**Estado**: compila, pasa `make check` (66 comprobaciones) y se ha ejecutado contra un servidor APRS-IS y un TNC KISS simulados. Sin probar contra un servidor real ni con radio.

Manual: [docs/MANUAL_ES.md](../MANUAL_ES.md).

---

# aprx 2.9.1+ea7jrs3

EA7JRS fork of aprx for Debian 13. On top of `ea7jrs2` it adds three improvements taken from the APRS LoRa+ iGate and moves the fork to GPL-3.

- **APRS-IS session**: aprx reads the server's `# logresp` answer and logs whether the login was *verified* or *UNVERIFIED*. Reconnection backs off from 5 s to 5 min instead of a fixed 10 s.
- **Configuration checker**: `aprx -C [-f aprx.conf]` checks the file without opening a radio or the network and exits with status 1 on errors.
- **Mic-E emergencies**: packets with the "Emergency" status heard on the radio go to the log and to the `emergencylog` file of `<logging>`.
- **Fix**: with `-L`, lines received from the server were used as a `printf` format; they are now written as data.
- **Licence**: the fork as a whole, GPL-3.0-or-later (`LICENSE`); the original aprx code keeps its 3-clause BSD licence (`LICENSE.BSD`).
- **Package**: CI builds the `.deb` on Debian 13 (amd64) and attaches it to the release.

Install: `sudo dpkg -i aprx_2.9.1+ea7jrs3_amd64.deb && sudo apt-mark hold aprx`. `/etc/aprx.conf` is kept.

**Status**: it builds, passes `make check` (66 checks) and was run against a simulated APRS-IS server and KISS TNC. Not tested against a real server or with a radio.

Manual: [docs/MANUAL_EN.md](../MANUAL_EN.md).
