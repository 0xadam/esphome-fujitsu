# Fujitsu diagnostic build — Linux, local Docker

Unpack to a private directory **outside shared folders**, using your normal Linux account. No existing ESPHome virtualenv is used. Do not use a remote Docker daemon. Review build.sh and the source before using real credentials.

```
umask 077
cp -n secrets.example.yaml secrets.yaml
nano secrets.yaml
bash build.sh
```
Use the same network name and credentials as your working setup. Use a distinct fallback hotspot password of at least eight characters. The supplied project used blank API and OTA passwords; these are not secure. Match the deployed settings for compatibility and keep access restricted to a trusted LAN. Web controls also lack authentication. Don't expose this device to the internet.

The first stage pulls the pinned ESPHome 2024.12.4 image and compiles with dummy settings in a new directory. Only the second stage mounts your secrets file, read-only, with container networking disabled. No Docker socket or device is passed through and neither step uploads. Don't share secrets.yaml, build logs or private-build.* (these contain generated C++, caches and firmware). Keep only the final aircon-diagnostic.ota.bin privately; never use a dummy or failed build. Back up your original known-good OTA file and arrange a recovery path before considering a flash. This is not a factory image.

## Reading results
Counters restart at boot and update every 15 seconds. Primary RX includes zones; Addressed nonzone RX is the gate used for the ESP32's normal replies. Seconds since addressed is -1 until the first matching frame. The one-second binary indicator is a recent traffic check, not proof of registration. Login counts all observed login frames. Complete RX counts eight-byte reads, not checksum-validated messages. Echo errors count incomplete or different readbacks, not a definitive electrical diagnosis. TX attempts count calls to the UART, not confirmed delivery. No extra bus writes or retries have been added.

Compare two snapshots at least 30 seconds apart. If zone and primary counts grow but addressed status stays zero, the device isn't processing climate frames for itself. If TX increases with echo errors, investigate the serial path and timing. Record the reset reason and uptime before restarting. A separate ESP reboot during an eventual OTA update may itself miss a startup handshake.
