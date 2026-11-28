# PS4 / DualShock 4: risultati dei test su hardware

> Aggiornato: 2026-11-28. Hardware: ESP32-S3 SuperMini, build `1.8.9-hotkeys.3`.
> Solo osservazioni sul nostro firmware e su un DS4 di proprietà dell'autore, letto con richieste standard
> sulla porta USB. Nessuna chiave, nessun dato di autenticazione, nessun materiale di terzi.
> Il protocollo PS4 di partenza (boot sequence, pairing, auth) è descritto nelle note di sviluppo locali.

## Test su PS4 reale e confronto con un DS4 vero (2026-11-28)

Hardware: dongle collegato alla PS4, log via `GET /api/usb-log` (letto dal Mac sul Wi-Fi del dongle).

### Risultati
- **Loop di pairing: risolto.** Con l'host echoed in `GET 0x12` la PS4 manda `SET 0x13`, `SET 0x14(02)`
  e poi, a ogni pressione del tasto PS, **un solo** `SET 0x14(01)` (raffiche rare, non più 1 Hz per 85 s).
- **Ma la PS4 non usa comunque il pad**: gli stick non muovono nulla, non arriva mai `0xF0`, e la console
  non rilegge `GET 0x12` dopo il pair. **La causa non è stabilita.** L'auth RSA resta un'ipotesi, ma
  non spiega da sola il rifiuto iniziale (le note sopra dicono che i cloni senza chiavi funzionano per ~8 min).
- **Ordine dei byte dell'host in `GET 0x12`**: provato anche invertito, nessuna differenza. Un DS4 vero rimanda
  l'host nello stesso ordine in cui la console l'ha scritto con `SET 0x13` → vale la copia diretta (ripristinata).

### Confronto con un DS4 vero (CUH-ZCT2x, collegato al Mac via USB, solo report standard)
Letti: descrittori USB, feature report `0x02 / 0xA3 / 0x12 / 0x81 / 0xA4 / 0xA8 / 0xA9 / 0xAB-0xAF`, report di input `0x01`.
Non letti né copiati: auth `0xF0-0xF3`, MAC Bluetooth e dati univoci del pad (il dongle tiene il suo MAC).

| Elemento | DS4 vero | Dongle prima | Dongle ora |
|---|---|---|---|
| Descrittore report HID | 507 B | identico (stesso hash) | identico |
| Device class/sub/proto | 0/0/0 | MISC/COMMON/IAD | 0/0/0 |
| Config bmAttributes / bMaxPower | `0xC0` / 500 mA | remote wakeup / 250 mA | `0xC0` / 500 mA |
| HID bInterval (EP 0x84 IN / 0x03 OUT) | 5 | 1 | 5 |
| Input `0x01` byte 30 (status) a riposo su USB | `0x1b` (cavo + batteria piena) | `0x09` (batteria, **senza** cavo) | `0x1b` |
| Input `0x01`: pacchetti touch / temperatura | 0 / 0 | 1 / `0x19` | 0 / 0 |
| Feature report non supportati | errore (STALL) | risposta di 1 byte | invariato |
| Audio EP / frequenza | `0x01` 132 B (32 kHz), `0x82` 34 B (16 kHz) | `0x02` 192 B, `0x83` 96 B (48 kHz) | **invariato** |

Nessuna di queste modifiche ha cambiato il comportamento della PS4. L'unica differenza rimasta nei descrittori
sono gli endpoint audio: sono costanti condivise con gli altri modi e col codice PCM a 48 kHz, quindi non
sono stati toccati (rischio di rompere l'audio del microfono). Se si riprende il lavoro: provare quelli, oppure
capire cosa fa scattare l'invio di `0xF0` su un DS4 vero collegato alla stessa PS4.

### Scartato
- Hook "plugin GoldHEN" che legga il dongle (Stadia HID / XInput) lato host PS4: discusso, non provato; richiede
  PS4 con jailbreak e verifica dell'accesso USB (`libSceUsbd`) e dell'iniezione dell'input dal plugin.

### Strumenti usati
Script Python (`hidapi` + `pyusb`) in un virtualenv fuori dal repo, per leggere i feature report e i descrittori
da un DS4 collegato al Mac e dal dongle collegato al Mac, con lo stesso script.
