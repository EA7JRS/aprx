# aprx · fork EA7JRS

**aprx** es un iGate y digipeater APRS para Linux de Matti Aarnio (OH2MQK) y Kenneth Finnegan (W6KWF). Este fork lo mantiene compilable e instalable en **Debian 13 (Trixie)** y es el aprx que usa [S.A.T.-APRS](https://github.com/EA7JRS/sat-aprs).

El programa original y su documentación siguen en [`README`](README), [`INSTALL`](INSTALL) y `man 8 aprx`. Los cambios de este fork están en [`ChangeLog`](ChangeLog).

## Qué cambia respecto al original

| Cambio | Por qué |
| :--- | :--- |
| Compila con GCC 10 a 14 | `aprx.h`, `netresolver.c` y `aprx-stat.c`: variables globales declaradas `extern` (GCC 10+ usa `-fno-common`); `ttyreader.c`: prototipo ISO de `aprx_cfmakeraw()` (GCC 14 rechaza el `int` implícito). |
| `kiss.c` original | Una versión anterior del fork eliminaba los bytes no imprimibles, lo que estropea las tramas AX.25 binarias, y no enlazaba. |
| Paquete Debian moderno | `debhelper` 13, objetivos `build-arch` / `build-indep`. |
| Sesión APRS-IS más estricta | Lee la respuesta `# logresp` del servidor y deja en el registro si entró *verified* o no (sin verificar, el servidor descarta todo lo que la estación pasa). Reconexión con espera creciente, de 5 s a 5 min, en vez de cada 10 s. |
| Comprobador de configuración | `aprx -C` revisa `aprx.conf` sin abrir radio ni red: indicativo, passcode, balizas (posición, símbolo, ruta), digipeater y registros. |
| Emergencias Mic-E | Un paquete Mic-E con estado «Emergency» oído por radio queda en el registro de aprx y en un archivo propio (`emergencylog`). |
| Arranca al instalarlo | `STARTAPRX="yes"`, como el paquete de Debian al que sustituye, y el script de arranque lee `DAEMON_OPTS` de `/etc/default/aprx`. |

Versión actual: `2.9.1+ea7jrs3` (mayor que la `2.9.1-1` de Debian, así que la sustituye).

## Instalación en Debian 13

### Con S.A.T.-APRS

```bash
cd /opt/sat-aprs
sudo sh tools/instalar-aprx.sh
```

El script compila este fork y lo instala respetando su `/etc/aprx.conf`. Además lo retiene en apt para que no vuelva el de Debian, lo deja arrancado y avisa si falta el registro de radio (`rflog`).

### A mano

```bash
sudo apt install -y git build-essential dpkg-dev debhelper fakeroot
git clone https://github.com/EA7JRS/aprx.git && cd aprx
./configure && make make-deb
sudo dpkg -i ../aprx_2.9.1+ea7jrs3_*.deb
sudo apt-mark hold aprx          # que apt no lo cambie por el de Debian
sudo nano /etc/aprx.conf
sudo systemctl restart aprx
```

Para que S.A.T.-APRS (Radio → aprx) vea el tráfico, `aprx.conf` necesita el registro de radio dentro de `<logging>`:

```
<logging>
  rflog /var/log/aprx/aprx-rf.log
</logging>
```

## Comprobar la configuración

```bash
aprx -C                      # /etc/aprx.conf
aprx -C -f otro.conf
```

Escribe una línea por cada cosa que encuentra, con el número de línea, y termina con estado 1 si hay errores:

- **ERROR**: lo que impide funcionar bien. `mycall` sin cambiar o no válido, passcode que no corresponde al indicativo, `<aprsis>` sin servidor, baliza sin posición o con el formato mal (`ddmm.mmN`, `dddmm.mmE`), ruta no válida, digipeater sin `transmitter`, sin `<source>` o con un transmisor sin `tx-ok true`.
- **WARNING**: lo que conviene mirar. Passcode -1 (solo recibe), sin balizas, ruta de baliza que carga el canal, `cycle-size` de menos de 10 minutos, `heartbeat-timeout 0`.
- **NOTE**: avisos. Sin `rflog`, o un símbolo que no es el habitual para un digipeater o un iGate.

No sustituye a la comprobación de sintaxis que hace aprx al arrancar: la completa.

## Emergencias Mic-E

Dentro de `<logging>`:

```
emergencylog /var/log/aprx/aprx-emergency.log
```

Cada paquete Mic-E con estado «Emergency» oído por radio escribe una línea, como mucho una por estación cada 10 minutos. Sin esa línea el aviso sale igualmente en el registro de aprx (`EMERGENCY Mic-E from ...`).

## Pruebas

`make check` compila y ejecuta las pruebas de lo añadido en este fork (`ea7ext.c`); no necesita radio ni red.

## Licencia

BSD de tres cláusulas, como el aprx original: vea [`LICENSE`](LICENSE). Los cambios de este fork se publican bajo la misma licencia.

---

*English:* fork of aprx that builds and installs on Debian 13 (GCC 14, debhelper 13). It also reads the APRS-IS `# logresp` answer, backs off when reconnecting (5 s to 5 min), checks the configuration with `aprx -C` and logs Mic-E emergencies (`emergencylog`). Build with `./configure && make make-deb`, then `sudo dpkg -i ../aprx_*.deb`. See [`ChangeLog`](ChangeLog) for the changes.
