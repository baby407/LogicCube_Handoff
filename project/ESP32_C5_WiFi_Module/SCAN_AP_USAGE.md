# C5 WiFi scan and AP (firmware v14 / protocol v6)

Upload both `ESP32_C5_WiFi_Module.ino` to the C5 and
`LogicCube_main/LogicCube_main.ino` (v5.4.0) to the S3. Keep each sketch's
headers in its sketch folder. Compilation, upload, and physical testing are
left to the user. No electrical wiring or pin mapping changes are required.

On the main LCD, open the connected **WiFi Module** entry to reach one unified
control screen directly. The main card for the selected left/right C5 opens this screen. There is no intermediate WiFi action menu for C5 v3+.

- UP/DOWN: select a row. RIGHT and OK perform the same selected action.
- The left column groups Scan band / Start Scan / View Results and
  AP band / Create or Stop AP / Network Tools.
  The right panel shows AP state, IP and clients. Protocol v6 credentials are configured in C5; see NETWORK_FEATURES.md.
- Scan band: both 2.4/5 GHz, 2.4 GHz only, or 5 GHz only.
- AP band: 2.4 GHz or 5 GHz. OK on Create AP starts it; OK on Stop AP stops it.
- Scan WiFi stops the AP and starts a scan. Clients are disconnected.
- The LCD shows AP state, channel, and connected client count.
- To change a running AP's band, stop it, select the other band, then create it.
- On the main home cards, direction buttons move selection; only OK opens a card.
- LEFT from a scan or View Results returns to the WiFi control screen.
  LEFT from the control screen returns to the home menu. Legacy module scans use the S3 radio.
- Changing Scan band keeps previous results; View Results displays their
  original scanned band until the next scan starts.

AP defaults (defined in `wifi_module_protocol.h`):

| Band | SSID | Channel |
| --- | --- | --- |
| 2.4 GHz | LogicCube-C5-2G | 6 |
| 5 GHz | LogicCube-C5-5G | 36 (non-DFS) |

Password: `LogicCube123`; AP address: `192.168.4.1`; up to four clients.
This is a local WiFi network with DHCP and no Internet uplink. A web server can be started explicitly in Network Tools. Radio country code is KR. The C5 has one radio; simultaneous APs
on both bands are not implemented. Radio remains off at boot and after scans
or AP stop. Scan results retain up to 60 networks. Combined scans explicitly
scan 2.4 GHz and then 5 GHz, retaining separate BSSID/channel records, including
APs with the same SSID. Results alternate bands; unused capacity is filled
from the other band. When more than 60 results are found, weaker entries are
omitted, with up to 30 retained per band if both bands have enough results.
Single-band scans store the 60 strongest networks in the selected band.
Fast scans use active probes on permitted channels, with 35 ms minimum and
100 ms maximum active dwell. Empty channels can finish at the minimum dwell.
DFS channels remain passive; their default passive dwell is set to 160 ms.
Scan packets initially wait 10 ms for
the C5 reply; transport/header/checksum errors restore the previous 20 ms
wait for the remainder of that scan. The main loop waits 1 ms instead of
10 ms while transferring results. AP and module identity waits are unchanged.
Protocol v5 transfers each record with one select request and two data
requests (25 and 20 bytes), instead of one select and nine data requests.
Record CRC checks remain. If bulk reads or checksums fail, the rest of the
scan uses the legacy five-byte chunks and 20 ms reply wait. The C5 reports
scan phase/total times; the S3 reports scan-ready, result-transfer and total
times in milliseconds. Shorter dwell can miss weak APs; rescan if needed.
Physical timing remains to be tested.
The C5 log reports requested/actual band mode and raw/stored counts per band.

The one-byte I2C commands and five-byte replies retain the existing transport:

| Command | Meaning |
| --- | --- |
| 0x20 / 0x22 / 0x23 | Scan both / 2.4 / 5 GHz |
| 0x21 | Scan status: `4C 53 (state<<6 | count) total_lo total_hi` |
| 0x24 / 0x25 | Start 2.4 / 5 GHz AP |
| 0x26 | Stop AP |
| 0x27 | AP status: `4C 41 state clients channel` |
| 0x80–0xBB | Select result index 0–59; reply `4C 52 index 00 00` |
| 0x40–0x48 | Read selected result's nine five-byte chunks |
| 0x50 / 0x51 | Protocol v5: read selected result's first 25 / last 20 bytes |

AP states: 0 off, 1 starting/stopping, 2 running, 3 failed. Starting an AP
is refused while scanning. The S3 waits three seconds after a radio command
before polling the affected port, then checks actual C5 status; sending a
command alone does not count as successful AP creation. AP status has a
15-second command deadline. Scan/result transfer has a 60-second deadline.
Protocol v2 C5 firmware still supports the default combined scan, but the
new band selection and AP controls require v3.
The extended result transport requires both C5 protocol v4 and main v5.3.2;
upload both for this update. The updated main can still read older v2/v3
scanners using their legacy six-result transport.
For fast bulk transfers upload C5 v13 and main v5.3.4 together. The updated
main supports v4 extended results, too, using five-byte chunks.

Physical verification:

1. Hot-plug the C5; confirm stable S3 operation and WiFi module detection.
2. Scan each band with a known AP in range; channels 1–14 are 2.4 GHz,
   while channels above 14 are 5 GHz. Hidden SSIDs can appear as `<hidden>`.
3. Create each AP separately; find its SSID on a compatible phone, connect
   with the password, and confirm the LCD client count increases.
4. Stop the AP; confirm its SSID disappears. Repeat after scanning.

Reference: https://docs.espressif.com/projects/esp-faq/en/latest/software-framework/wifi.html
The APIs were checked against the installed Arduino-ESP32 3.3.12 source.

Network / station / TCP / UDP / HTTP commands and full feature inventory: [NETWORK_FEATURES.md](NETWORK_FEATURES.md).
