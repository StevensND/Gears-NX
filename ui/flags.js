// gears-nx-installer: simple SVG flags for the language picker (from lm-nx-installer's lib/flags.js, StevensND).

const stripesV = (colors) =>
  `<svg viewBox="0 0 3 2" preserveAspectRatio="none">${colors
    .map((c, i) => `<rect x="${(3 / colors.length) * i}" width="${3 / colors.length}" height="2" fill="${c}"/>`)
    .join('')}</svg>`;
const stripesH = (colors) =>
  `<svg viewBox="0 0 3 2" preserveAspectRatio="none">${colors
    .map((c, i) => `<rect y="${(2 / colors.length) * i}" width="3" height="${2 / colors.length}" fill="${c}"/>`)
    .join('')}</svg>`;

export const FLAGS = {
  uk:
    '<svg viewBox="0 0 60 30"><clipPath id="uk-clip"><path d="M30,15 h30 v15 z v15 h-30 z h-30 v-15 z v-15 h30 z"/></clipPath>' +
    '<rect width="60" height="30" fill="#012169"/><path d="M0,0 L60,30 M60,0 L0,30" stroke="#fff" stroke-width="6"/>' +
    '<path d="M0,0 L60,30 M60,0 L0,30" clip-path="url(#uk-clip)" stroke="#c8102e" stroke-width="4"/>' +
    '<path d="M30,0 v30 M0,15 h60" stroke="#fff" stroke-width="10"/><path d="M30,0 v30 M0,15 h60" stroke="#c8102e" stroke-width="6"/></svg>',
  spain:
    '<svg viewBox="0 0 750 500"><rect width="750" height="500" fill="#c60b1e"/>' +
    '<rect y="125" width="750" height="250" fill="#ffc400"/></svg>',
  france: stripesV(['#0055a4', '#fff', '#ef4135']),
  germany: stripesH(['#000', '#dd0000', '#ffce00']),
  italy: stripesV(['#009246', '#fff', '#ce2b37']),
  // the three bands with the eagle on its cactus reduced to its colours, a brown disc ringed in green, so it reads at
  // button size
  mexico:
    '<svg viewBox="0 0 21 12"><rect width="21" height="12" fill="#006847"/><rect x="7" width="7" height="12" fill="#fff"/>' +
    '<rect x="14" width="7" height="12" fill="#ce1126"/><circle cx="10.5" cy="6" r="2.1" fill="#8c5a2b"/>' +
    '<path d="M8.6,7.2 a2.1,2.1 0 0 0 3.8,0" fill="none" stroke="#006847" stroke-width="0.6"/></svg>',
  // Korea and China as nfsmw-nx-installer's lib/flags.js draws them
  korea:
    '<svg viewBox="0 0 3 2"><rect width="3" height="2" fill="#fff"/><circle cx="1.5" cy="1" r="0.5" fill="#0047a0"/>' +
    '<path d="M1,1 a0.5,0.5 0 0 1 1,0 a0.25,0.25 0 0 1 -0.5,0 a0.25,0.25 0 0 0 -0.5,0" fill="#cd2e3a"/></svg>',
  china: chinaFlag(),
};

// One big star and four small ones in an arc, each small star pointing at the centre of the big one. Drawn much
// bigger than on the real flag (6.5 and 2.4 instead of 3 and 1, with a wider arc) so that at button size the big
// star is as easy to see as the circle on the flag of Japan.
function chinaFlag() {
  const star = '0,-1 0.2245,-0.309 0.9511,-0.309 0.3633,0.118 0.5878,0.809 0,0.382 -0.5878,0.809 -0.3633,0.118 -0.9511,-0.309 -0.2245,-0.309';
  const at = (transform) => `<polygon points="${star}" transform="${transform}" fill="#ffff00"/>`;
  return '<svg viewBox="0 0 30 20"><rect width="30" height="20" fill="#ee1c25"/>' +
    at('translate(8 9) scale(6.5)') +
    at('translate(16.5 2.8) rotate(-126.11) scale(2.4)') +
    at('translate(20 7.2) rotate(-98.53) scale(2.4)') +
    at('translate(20 12.2) rotate(-75.07) scale(2.4)') +
    at('translate(16.5 16.4) rotate(-48.96) scale(2.4)') +
    '</svg>';
}
