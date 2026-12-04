# aprx, fork EA7JRS · Manual

Versión 2.9.1+ea7jrs3 · © 2026 Manuel - EA7JRS · GPL-3.0 · *English: [MANUAL_EN.md](MANUAL_EN.md)*

Este manual cubre lo que añade el fork. Todo lo demás (interfaces, digipeater, filtros, telemetría) es el aprx original: `man 8 aprx` y [`doc/aprx-manual.pdf`](../doc/aprx-manual.pdf).

## 1. Instalar

Vea el [README](../README.md#instalación-en-debian-13). Tras instalar, el servicio queda arrancado y la configuración está en `/etc/aprx.conf`.

```bash
sudo systemctl status aprx
sudo tail -f /var/log/aprx/aprx.log
```

## 2. Configuración mínima

Un iGate de solo recepción con un TNC KISS (por ejemplo Dire Wolf en el puerto 8001):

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
  beacon symbol "R&" $myloc comment "iGate de solo recepción"
</beacon>
```

- La posición va en grados y minutos con centésimas: `ddmm.mmN` y `dddmm.mmE` (tres cifras de grados en la longitud).
- `rflog` es el registro que lee S.A.T.-APRS.
- El símbolo habitual es `R&` para un iGate que solo recibe, `I&` si también transmite, y uno de digipeater (`/#`, `L#`, `1#`) si digipea.

## 3. Comprobar la configuración

```bash
aprx -C                      # /etc/aprx.conf
aprx -C -f otro.conf
```

No abre ninguna radio ni conexión. Escribe una línea por hallazgo, con el número de línea del archivo, y termina con estado 1 si hay algún error (sirve en un script).

| Nivel | Qué mira |
| :--- | :--- |
| **ERROR** | `mycall` ausente, sin cambiar (N0CALL) o no válido. Passcode que no corresponde al indicativo. `<aprsis>` sin `server`. Baliza sin posición, con el formato mal o con la posición del ejemplo. Símbolo que no son dos caracteres. Ruta de baliza no válida (RELAY, TRACE, WIDE a secas, más de 3 saltos). `<digipeater>` sin `transmitter`, sin `<source>`, o con un transmisor cuya interfaz no tiene `tx-ok true`. `viscous-delay` fuera de 0 a 9. |
| **WARNING** | Passcode -1 (el servidor no acepta lo que pasa la estación). Sin balizas. Ruta que carga el canal (WIDE1-1 en una estación fija, WIDEn-N con n mayor que 2). `cycle-size` de menos de 10 minutos. `heartbeat-timeout 0`. `maxreq` mayor que 3. SSID con letras. Sin `<interface>`. |
| **NOTE** | Sin `rflog`. Símbolo que no es el habitual de un digipeater o de un iGate. |

No sustituye a la comprobación de sintaxis que hace aprx al arrancar (`aprx -d` la enseña): la completa. No conoce la frecuencia de la radio, así que no mira el plan de banda.

## 4. Sesión con los servidores APRS-IS

Al conectar, el servidor contesta al login. En `/var/log/aprx/aprx.log`:

```
CONNECT APRSIS rotate.aprs2.net:14580
LOGIN APRSIS rotate.aprs2.net:14580 verified as EA7XXX-10
```

Si pone `UNVERIFIED`, el passcode no corresponde al indicativo: el servidor mantiene la conexión pero **descarta todo lo que la estación pasa**. `aprx -C` avisa de esto antes de arrancar.

Cuando la conexión cae, aprx reintenta a los 5 s, y si sigue fallando espera 10, 20, 40… hasta 5 minutos entre intentos. Un login verificado devuelve la espera a 5 s. Si el servidor deja de mandar datos durante `heartbeat-timeout` (120 s de serie), aprx cierra y reconecta.

## 5. Emergencias Mic-E

Un paquete Mic-E con el estado «Emergency» oído por radio deja siempre una línea en el registro de aprx:

```
EMERGENCY Mic-E from EA7XXX-9 heard on EA7XXX-10
```

Con `emergencylog` en `<logging>`, además escribe en ese archivo la hora, la interfaz, la estación y la trama completa. Para no llenarlo, cada estación se anota como mucho una vez cada 10 minutos. Lo que llega de APRS-IS no cuenta: solo lo oído por radio.

Otro programa puede vigilar ese archivo (`tail -F`) para lanzar el aviso que haga falta.

## 6. Problemas habituales

| Síntoma | Qué mirar |
| :--- | :--- |
| La estación no aparece en aprs.fi | `aprx -C`. En el registro, `UNVERIFIED` = passcode; sin `CONNECT` = red o servidor. |
| aprx no arranca | `aprx -d -f /etc/aprx.conf` enseña el error de sintaxis y su línea. |
| S.A.T.-APRS no ve tráfico | Falta `rflog` en `<logging>`. |
| apt vuelve a poner el aprx de Debian | `sudo apt-mark hold aprx`. |
| No digipea | La interfaz del `transmitter` necesita `tx-ok true`. |

## 7. Pruebas

`make check` compila y ejecuta las pruebas de lo añadido (`ea7ext.c`, 66 comprobaciones). No necesita radio ni red. La CI del repositorio las pasa en Debian 13 y construye el paquete.
