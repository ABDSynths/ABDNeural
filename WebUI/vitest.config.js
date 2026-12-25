import { defineConfig } from 'vitest/config';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const root = path.dirname(fileURLToPath(import.meta.url));
const bankManagerWorkspaceRoot = path.resolve(root, '../../ABDBankManager/packages/workspace/src');

export default defineConfig({
  test: {
    environment: 'jsdom',
    include: ['tests/**/*.test.js'],
    // El setup es compartido con el resto de la suite (polyfill de PointerEvent
    // para los controles): vive fuera de esta raíz y Vite necesita permiso.
    setupFiles: ['../../ABDShared/tests/setup.js'],
  },
  server: {
    fs: { allow: [root, path.resolve(root, '../..'), bankManagerWorkspaceRoot] },
  },
  resolve: {
    alias: {
      '@abdsynths/bank-manager-workspace': bankManagerWorkspaceRoot,
    },
  },
});
