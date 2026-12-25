import { defineConfig } from 'vite';
import react from '@vitejs/plugin-react';

const target = process.env.VITE_DEVICE_URL || 'http://192.168.4.1';
const wsPort = process.env.VITE_WS_PORT || '81';

export default defineConfig({
  plugins: [react()],
  server: {
    proxy: {
      '/api': { target, changeOrigin: true },
      '/ws': {
        target: `${target.replace(/^http/, 'ws').replace(/:\d+$/, '')}:${wsPort}`,
        ws: true,
        changeOrigin: true,
        rewrite: () => '/',
      },
    },
  },
});
