# Peko Presser — control website

Installable PWA that talks to your ESP32 over **Wi-Fi** (HTTP + WebSocket) or **Bluetooth**.

## Local develop

```bash
cd web
npm install
npm run dev
```

## Build + copy onto the device SD card

```bash
npm run sync-device
```

Then copy `arduino/PekoActuatorESP32/data/www/` to the SD card as **`/www`**.  
Open `http://pekopresser.local/` (or `http://192.168.4.1/` SoftAP).

## GitHub Pages

Workflow: `.github/workflows/pages.yml`  
Expected URL after enabling Pages:

**https://langerweston-web.github.io/gd-macro-presser/**

### What you must enable on GitHub

1. Repo **Settings → Pages → Source: GitHub Actions**
2. Settings → Actions → General: allow Actions / Pages deploy
3. Push to `main` (or run the workflow manually)

### Mixed content (important)

The Pages site is **HTTPS**. Browsers block Wi-Fi calls to `http://192.168.x.x`.  
From the Pages site use **Bluetooth** (Chrome/Edge/Android), **or** open the same app from the device over HTTP.

iPhone: no Web Bluetooth — use the device-served page over Wi-Fi.
