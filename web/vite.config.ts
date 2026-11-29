import { defineConfig } from 'vite';
import { VitePWA } from 'vite-plugin-pwa';

// Relative base works on GitHub Pages (/gd-macro-presser/) and on the ESP32 (/).
export default defineConfig({
  base: './',
  plugins: [
    VitePWA({
      registerType: 'autoUpdate',
      includeAssets: ['icons/icon.svg', 'icons/icon-192.png', 'icons/icon-512.png'],
      manifest: {
        name: 'Peko Presser',
        short_name: 'Peko',
        description: 'Control your Geometry Dash macro presser',
        theme_color: '#0b1220',
        background_color: '#0b1220',
        display: 'standalone',
        orientation: 'any',
        start_url: './',
        scope: './',
        icons: [
          { src: 'icons/icon-192.png', sizes: '192x192', type: 'image/png' },
          { src: 'icons/icon-512.png', sizes: '512x512', type: 'image/png' },
          { src: 'icons/icon-512.png', sizes: '512x512', type: 'image/png', purpose: 'maskable' },
        ],
      },
      workbox: {
        globPatterns: ['**/*.{js,css,html,ico,png,svg,woff2}'],
        navigateFallback: 'index.html',
      },
    }),
  ],
  server: { port: 4177, host: true },
  preview: { port: 4177, host: true },
  // No source maps in dist — sync-device copies into ESP32 data/www.
  build: { outDir: 'dist', sourcemap: false },
});
