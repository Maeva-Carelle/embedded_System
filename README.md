# WS2025

```bash
git clone https://code.fbi.h-da.de/eingebettete-systeme/arduino-due/ws2025.git
code ws2025
```
# VSCode Tasks
- **OpenOCD**: Startet automatisch. Muss neu gestartet werden, wenn die Verbindung zur Hardware unterbrochen wurde.
- **Minicom**: Dient zur Kommunikation über die serielle Schnittstelle.

# Remote-Verbindung zum Auto
Das Passwort wird im entsprechenden Praktikum bereitgestellt (bei beiden Verbindungen identisch).
1. Mit dem WLAN-Hotspot verbinden (**SSID**: `escarpi5[Autofarbe]` z. B. `escarpi5orange`)
2. Zwei SSH-Verbindungen aufbauen: `ssh escarpi5@10.42.0.1`
3. Auf dem Fahrzeug entsprechende Skripte zum Starten von Minicom und OpenOCD ausführen: `./start_openocd_due.sh` und `./start_minicom.sh`
