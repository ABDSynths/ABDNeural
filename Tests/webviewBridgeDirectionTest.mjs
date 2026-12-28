/**
 * ABDNeural — ejecuta el guard de dirección del canal WebView2 sobre `Source/`.
 *
 * El guard vive en `ABDSharedCode/WebView2Bridge/testing/webviewBridgeDirection.js` y lo
 * comparten todos los hosts: comprueba que el código C++ nunca alcanza los listeners del
 * WebUI con `backend.emitEvent` (canal JS → nativo, ahí el mensaje se descarta en silencio)
 * y que el fichero que debe emitir lo hace con `emitEventIfBrowserIsVisible`.
 *
 * ABDNeural no tiene runner JS, así que se lanza con `node` directamente desde ctest.
 * Salida: exit code 0 si el canal está bien, 1 si hay algún problema (con el detalle).
 */

import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath, pathToFileURL } from 'node:url';

const testsDirectory = path.dirname(fileURLToPath(import.meta.url));
const guardCandidates = [
  path.resolve(testsDirectory, '../../ABDShared/Packages/WebView2Bridge/testing/webviewBridgeDirection.js'),
  path.resolve(testsDirectory, '../../ABDSharedCode/WebView2Bridge/testing/webviewBridgeDirection.js'),
];
const { checkBridgeDirection, formatFindings } = await import(
  pathToFileURL(guardCandidates.find((p) => fs.existsSync(p)) ?? guardCandidates[0]).href
);
const repositoryRoot = path.dirname(testsDirectory);

// La superficie que emite hacia el WebUI, en ruta RELATIVA a `Source/`: la vista
// del editor del plugin (`Source/WebUI/NeuronikWebView.h`). La mitad positiva del
// guard falla si deja de hacerlo, que es justo el fallo silencioso que vigila.
const result = checkBridgeDirection({
  sourceRoot: path.join(repositoryRoot, 'Source'),
  emitters: ['WebUI/NeuronikWebView.h'],
});

console.log(`Bridge direction guard — ${result.scanned} ficheros C++ analizados en Source/`);

if (!result.ok) {
  console.error(formatFindings(result));
  process.exit(1);
}

console.log(formatFindings(result));
