// gears-nx-installer (2026-12-02, the user: show the SHA-256 of what is chosen): the SHA-256 of a whole file (the disc
// image, several GB) off the page's thread, 16 MB at a time, with its progress. In: { file }. Out: { progress } (0-1),
// then { hash } or { error }.
import { Sha256 } from './lib/sha256.js';

const CHUNK = 16 << 20;

onmessage = async ({ data }) => {
  const { file } = data;
  try {
    const hash = new Sha256();
    let shown = -1;
    for (let at = 0; at < file.size; at += CHUNK) {
      hash.update(new Uint8Array(await file.slice(at, Math.min(at + CHUNK, file.size)).arrayBuffer()));
      const percent = Math.floor((100 * Math.min(at + CHUNK, file.size)) / file.size);
      if (percent !== shown) {
        shown = percent;
        postMessage({ progress: percent / 100 });
      }
    }
    postMessage({ hash: hash.hex() });
  } catch (error) {
    postMessage({ error: error.message || String(error) });
  }
};
