// gears-nx-installer: the page's texts in the eight languages of the game (the layout of lm-nx-installer's lib/i18n.js, StevensND).
// Static texts in index.html name their key with data-i18n (plain text) or data-i18n-html (text with markup);
// app.js fills the rest with t(key, params), where {name} in a text is replaced by params.name.

// The languages the Xbox 360 disc itself has (its WarGame/Localization texts: INT, ESN, ESM, FRA, DEU, ITA, KOR and CHI,
// which is Traditional Chinese), with the flags nfsmw-nx-installer uses.
export const LANGUAGES = [
  { code: 'en', name: 'English', flag: 'uk' },
  { code: 'es', name: 'Español (España)', flag: 'spain' },
  { code: 'es-MX', name: 'Español (México)', flag: 'mexico' },
  { code: 'fr', name: 'Français', flag: 'france' },
  { code: 'de', name: 'Deutsch', flag: 'germany' },
  { code: 'it', name: 'Italiano', flag: 'italy' },
  { code: 'ko', name: '한국어', flag: 'korea' },
  { code: 'zh-Hant', name: '繁體中文', flag: 'china' },
];

const link = (url, text) => `<a href="${url}" target="_blank" rel="noopener">${text}</a>`;
// TO REVIEW: the port's public repository and its issues page (placeholders until the repository is published)
const REPO = 'https://github.com/StevensND/gears-nx';
const ISSUES = `${REPO}/issues`;
const BASE = 'https://github.com/ChanseyIsTheBest/renut_nx_ultimate_base';
const RENUT = 'https://github.com/masterspike52/reNut';
const CHANSEY = 'https://github.com/ChanseyIsTheBest';
const SPHAIRA = link('https://github.com/NaGaa95/sphaira/releases', 'Sphaira');
const YOUTUBE = 'https://www.youtube.com/@StevensxD';
const B = link(BASE, 'Renut NX Ultimate Base');
const RX = '<strong>ReXGlue</strong>';
const RN = link(RENUT, 'reNut');
// The SHA-256 of the disc image the release was made from, so a player can check theirs before choosing it
const ISO_SHA = '<code class="hash">5b52cc0de1e1b94510cccc776182bdb50b69ae44103ee981f54d4988717f2906</code>';
const XEX_SHA = '<code class="hash">df1041da72d2b947e3bb2f701a19fde9e84488dc848fea2decd6d43434efe2d1</code>';
const XEXP_SHA = '<code class="hash">61ae4a1a9d81cce0a2a41589a5fc540a85e9bf6ef7b72542988923c1bd123490</code>';
const DK = link('https://github.com/devkitPro/deko3d', 'Deko3D');
// The prompts of renut_nx_ultimate_base for porting an Xbox 360 game, and for moving a finished port onto the base
const PROMPT_PORT = `${BASE}/blob/main/docs/porting-a-360-game-prompt.md`;
const PROMPT_REBASE = `${BASE}/blob/main/docs/rebasing-a-port-prompt.md`;
// StevensND's other ports, each with its repository and its web installer
const MY_PORTS = [
  ['Need for Speed: Most Wanted', 'nfsmw-nx', 'https://github.com/StevensND/nfsmw-nx', 'https://stevensnd.github.io/nfsmw-nx-installer/'],
  ["Luigi's Mansion", 'lm-nx', 'https://github.com/StevensND/lm-nx', 'https://stevensnd.github.io/lm-nx/'],
];
const myPorts = (intro, repo, installer) =>
  `<p>${intro}</p>` + MY_PORTS.map(([game, name, r, i]) =>
    `<h3>${game} · ${name}</h3><p>${link(r, repo)} · ${link(i, installer)}</p>`).join('');
// French puts a non-breaking space before ":" and "?".
const NB = ' ';

// The controls table: the face buttons by letter (Switch A is Xbox A), as gears-nx ships them (input_xbox_layout =
// false in app/gears_switch.toml), and each one's action in the game (checked by the user on the console).
const keys = (head, rows) =>
  `<table class="keys"><tbody><tr>${head.map((h) => `<th>${h}</th>`).join('')}</tr>` +
  rows.map((r) => `<tr>${r.map((c) => `<td>${c}</td>`).join('')}</tr>`).join('') + '</tbody></table>';
const PADS = [
  ['Left stick', 'Left stick'], ['Right stick', 'Right stick'], ['LT', 'ZL'], ['RT', 'ZR'], ['A', 'A'], ['B', 'B'],
  ['X', 'X'], ['Y', 'Y'], ['LB', 'L'], ['RB', 'R'], ['D-pad', 'D-pad'], ['START', '+'], ['BACK', '−'],
];
const controls = (head, names, actions) =>
  keys(head, PADS.map(([x, s], i) => [names[x] || x, names[s] || s, actions[i]]));

const TEXTS = {
  en: {
    forwarderShotAlt: "Sphaira's Create Forwarder screen for Gears Of War, with Address Space set to 39-bit.",
    menuTitle: 'Menu',
    menuOpen: 'Open menu',
    menuClose: 'Close menu',
    menuInstaller: 'Installer',
    menuHelp: 'Help',
    menuAbout: 'About',
    menuLinks: 'Links',
    menuDisclaimer: 'Disclaimer',
    menuCredits: 'Credits',
    navHowto: 'How to use the installer',
    navRequirements: 'Requirements',
    navControls: 'Controls',
    navFaq: 'FAQ',
    navTrouble: 'Troubleshooting',
    navReport: 'Report a bug',
    navNews: 'Changelog',
    navMedia: 'Screenshots & videos',
    helpButton: 'Help',
    languageBar: 'Language',
    backToSteps: 'Back to the installer',
    lead:
      'Builds the <strong>Nintendo Switch</strong> package of <strong>Gears of War</strong> from your own ' +
      '<strong>Xbox 360</strong> copy. <span class="line">Everything runs in <strong>this browser</strong>: nothing is uploaded.</span><br>' +
      `The port is built on ${B} by <strong>ChanseyIsTheBest</strong>, with the ${RX} SDK and the ${DK} renderer.`,
    step1: '1. Choose your game files',
    gameName: 'Gears of War · Xbox 360 disc',
    updateName: 'Title update 5',
    chooseIso: 'Disc image (.iso)',
    chooseFolder: 'Extracted folder',
    choosePackage: 'Update package',
    regionName: 'Region',
    regionSpain: 'Spain',
    regionLatam: 'Latin America',
    regionChosen: 'Spanish from <strong>{region}</strong> (voices and texts), already set in <code>gears.toml</code>. Other languages are not affected.',
    gameNotChosen: 'Not chosen yet. The disc as an <code>.iso</code>, or the folder it was extracted to (with <code>default.xex</code> and <code>WarGame/</code>).',
    updateNotChosen: 'Not chosen yet. The <code>LIVE</code> package of title update 5, the folder that holds it, or the folder it was extracted to (with <code>default.xexp</code>).',
    ownCopy:
      '<span class="own"><strong>Important:</strong> you need your own copy, dumped from your console: the <strong>Xbox 360 disc</strong> of ' +
      'Gears of War <strong>and its title update 5</strong>.</span><span class="shas"><span class="sha">SHA-256 of the right <code>.iso</code>: ' + ISO_SHA + '</span>' +
      '<span class="sha">' + 'SHA-256 of the right <code>default.xex</code>: ' + XEX_SHA + '</span>' +
      '<span class="sha">' + 'SHA-256 of the right <code>default.xexp</code>: ' + XEXP_SHA + '</span></span>',
    step2: '2. Create the package',
    step2First: 'If you are installing the game for the first time, use:',
    create: 'Create gears-nx.zip',
    step2Update: 'If the game is already installed and you only want to update it (the game program and its gears.toml; your shaders and saves stay as they are), use:',
    createUpdate: 'Create gears-nx-update.zip',
    step2Needs: 'Both need the disc and the title update chosen in step 1. The full one makes the shaders from them; the update only checks them and takes a few seconds.',
    step3: '3. Copy it to the Switch',
    step3Extract:
      'Extract the downloaded <code>.zip</code> to the <strong>root of the SD card</strong>: it makes ' +
      '<code>switch/gears-nx/</code>. To update, copy the two files of the update zip into that folder.',
    step3Start:
      'Start the game with the <strong>Gears Of War</strong> forwarder from the Home screen. If you do not have it yet, ' +
      `make it in ${SPHAIRA}: find the game, press X, choose <strong>Install Forwarder</strong>, set ` +
      '<strong>Address Space</strong> to <strong>39-bit</strong> and choose <strong>Create Forwarder</strong>.',
    step3Shaders: 'The shaders are already in the package: the first start only loads them, it does not compile them.',
    filesChosen: '{what}: {count} files, {size}',
    checkingXex: 'Checking default.xex...',
    noXex: 'No default.xex: choose the folder the disc was extracted to, or the disc image.',
    unsupportedXex: 'This default.xex is not one this release supports. Its SHA-256: {hash}',
    missingFiles: 'Files are missing ({list}): choose the whole extracted game.',
    gameSupported: 'Gears of War ({edition}), supported.',
    notIso: '{name} is not an Xbox 360 disc image.',
    checkingUpdate: 'Checking the update...',
    noUpdateRelease: 'This release takes no title update.',
    updateSupported: 'Title update 5, supported.',
    shaXex: 'default.xex SHA-256',
    shaIso: '.iso SHA-256',
    shaXexp: 'default.xexp SHA-256',
    shaWorking: 'working it out… {percent} %',
    shaRight: '✓ right',
    shaOther: 'not the reference one (another dump: it works anyway, since default.xex is supported)',
    shaMake: 'work it out',
    notPackage: '{name} is not an Xbox 360 package: choose the update\'s own file (a LIVE package, named like TU_...).',
    noXexp: 'No default.xexp and no update package in this folder.',
    noStreaming: 'This browser cannot stream a download (no service workers). Use an up-to-date Chrome, Edge or Firefox.',
    preparing: 'Preparing...',
    working: 'Making {name}...',
    downloadStarted: 'Download started: {name}, about {size}. Keep this page open until it finishes.',
    ready: '{name} is ready.',
    finished: 'Finished in {seconds} s: {name} is {size}.',
    failed: 'It did not work.',
    error: 'Error: {message}',
    sourceCode: 'Source Code',
    signature: 'a StevensND project',
    legal:
      'Gears of War is a trademark of Microsoft Corporation. The background artwork is © Microsoft Corporation and Epic Games. Xbox 360 is a trademark of Microsoft; Nintendo Switch is a ' +
      'trademark of Nintendo. gears-nx is an unofficial fan project, not affiliated with, endorsed or sponsored by Epic ' +
      'Games, Microsoft or Nintendo. This site does not host or distribute game data or shaders: your files are read only ' +
      'inside your browser, are never uploaded, and everything is made on your own computer. You need your own legally ' +
      'obtained copy of the game.',
    pageHowto:
      '<h3>Before you start</h3><ul><li>Dump your Xbox 360 disc of Gears of War as an <code>.iso</code>, or extract it ' +
      'to a folder (it must hold <code>default.xex</code> and <code>WarGame/</code>).</li><li>Get title update 5 from the ' +
      'same console: the <code>LIVE</code> package (named like <code>TU_...</code>) or the folder it was extracted to.</li>' +
      '<li>Use an up-to-date Chrome, Edge or Firefox on a computer. Making the package takes a while: the shaders are ' +
      'compiled on all the cores of your computer.</li></ul>' +
      '<h3>Step by step</h3><ol><li>In step 1, choose the disc (image or folder). Its row turns green when it is supported.</li>' +
      '<li>Choose title update 5 in the second row.</li><li>In step 2, choose <strong>Create gears-nx.zip</strong> the first ' +
      'time, or <strong>Create gears-nx-update.zip</strong> to update a game already installed. The zip downloads while it ' +
      'is made: keep the page open until it finishes.</li><li>Extract the zip to the root of the SD card and start the game ' +
      'with the Gears Of War forwarder.</li></ol>',
    pageRequirements:
      '<h3>What you need</h3><ul><li>A Nintendo Switch that can run homebrew, with custom firmware such as ' +
      '<strong>Atmosphère</strong>.</li><li>Your own <strong>Xbox 360 disc of Gears of War</strong> and its ' +
      '<strong>title update 5</strong>, dumped from your console.</li><li>Free space on the SD card for the whole game ' +
      '(several GB), and the same space on your computer for the zip.</li><li>A computer with an up-to-date browser.</li></ul>' +
      '<h3>How to start it</h3><p>With the <strong>Gears Of War</strong> forwarder made in Sphaira with ' +
      '<strong>Address Space</strong> set to <strong>39-bit</strong>, from the Home screen.</p>',
    pageControls:
      '<p>The Switch controller works as an Xbox 360 controller, with each button by its letter: the Switch\'s A is the Xbox A.</p>' +
      controls(['Xbox 360', 'Switch', 'Action'], {}, ['Move', 'Camera', 'Aim', 'Fire', 'Cover, roadie run, evade', 'Melee',
        'Reload, use, pick up', 'Look at the point of interest', 'Tactical display', 'Active reload', 'Choose weapon',
        'Pause', 'Objectives']) +
      `<h3>Gyro aiming</h3><p>You can also aim by moving the controller (gyro). It is <strong>off</strong> by default: turn it on in the game's own controller options, in the <strong>GIROSCOPIO</strong> row (below Triggers), or in <code>switch/gears-nx/gears.toml</code> with <code>gears_gyro_aiming = "aim"</code> (while ZL is held) or <code>"always"</code> (all the time).</p>`,
    pageFaq:
      '<h3>Why do I need my own copy?</h3><p>This page does not host or send any part of the game: it builds the package ' +
      'from the copy you own, inside your browser.</p><h3>Which edition works?</h3><p>Only the <strong>Xbox 360 disc</strong> ' +
      'with <strong>title update 5</strong>. The page checks both and tells you if a file is not the right one.</p>' +
      '<h3>Is anything uploaded?</h3><p>No. Your files are read only in your browser and the zip is saved straight to ' +
      'your computer.</p><h3>How do I update?</h3><p>Make <code>gears-nx-update.zip</code> on this page and copy its two files into <code>switch/gears-nx/</code>, ' +
      'replacing the ones there. It holds the new program and its <code>gears.toml</code> (your settings go back to their defaults); the shaders and saves already on your console stay as they are.</p><h3>What are the shaders?</h3><p>Small programs for the GPU. This page makes them from your own game ' +
      'files and compiles them for the Switch while it makes the package, so the first start only loads them.</p>' +
      '<h3>Where are the settings?</h3><p>The game writes <code>switch/gears-nx/gears.toml</code> at its first start.</p>' +
      '<h3>Why does the game say "Disc Read Error"?</h3><p>The game could not read one of its files: it is missing or incomplete. It happens when the game is put together by hand (only the NRO from Releases with files from elsewhere, or without the <code>update/</code> folder of title update 5), or when the zip is not extracted or copied whole to the SD card. See <a href="#troubleshooting">Troubleshooting</a>.</p>' +
      `<h3>Do you want to make a port from Xbox 360 to Nintendo Switch?</h3><p>Use ${link(PROMPT_PORT, 'this prompt')}.</p><h3>Do you already have a port from Xbox 360 to Nintendo Switch and want to improve its performance?</h3><p>Use ${link(PROMPT_REBASE, 'this other prompt')}.</p>`,
    pageTrouble:
      '<h3>The page does not accept my disc</h3><p>It needs the Xbox 360 disc, whole: an <code>.iso</code> or the full ' +
      'extracted folder. Other editions and incomplete copies are refused, and the page names what is missing.</p>' +
      '<h3>The page does not accept my update</h3><p>It must be title update 5 of the same game: its <code>LIVE</code> ' +
      'package, or the folder with <code>default.xexp</code>.</p><h3>The download stops</h3><p>Keep the page open and ' +
      'the computer awake until it finishes, and check there is enough free space for the zip.</p>' +
      '<h3>The game does not start</h3><p>Check that <code>switch/gears-nx/</code> is at the root of the SD card and that ' +
      'the forwarder uses <strong>39-bit</strong> Address Space.</p><h3>"Disc Read Error" while loading</h3><p>A file of the game is missing or damaged. Make <code>gears-nx.zip</code> again on this page from your disc and title update 5, and extract it whole to the root of the SD card, letting it replace the files that are there; do not use only the NRO from Releases. If it still happens, add <code>log_level = "warning"</code> and <code>log_file_writer = true</code> to <code>switch/gears-nx/gears.toml</code>, make it happen again and send the files of <code>switch/gears-nx/logs/rex/</code> with ' + link(ISSUES, 'your report') + '.</p><p>Something else? See <a href="#report">Report a bug</a>.</p>',
    pageReport:
      `<p>Found a bug? Open an issue on ${link(ISSUES, 'GitHub')}. Please include:</p><ul><li>The version of gears-nx you ` +
      'installed.</li><li>Whether you play docked or in handheld mode.</li><li>What you were doing just before the problem, ' +
      'and whether it happens again.</li><li>The files in <code>switch/gears-nx/logs/</code>, if there are any.</li>' +
      '<li>A photo or a video, if it is something you can see or hear.</li></ul>',
    pageNews: '<h3>1.0.1</h3><ul><li>Split-screen co-op: press <strong>Y on the second controller</strong> to sign in player 2. Until then any controller plays player 1.</li><li>Gyro aiming: the Pro Controller\'s left-right turn fixed, a new option to invert it, and in split-screen each player aims with their own controller.</li><li>Latin American Spanish (Region option, under Language).</li><li>Fixes and speed-ups from renut_nx_ultimate_base.</li></ul><h3>1.0.0</h3><ul><li>First release: native port of <strong>Gears of War</strong> (Xbox 360, title update 5) to Nintendo Switch.</li><li>This page makes the whole package in your browser, shaders included.</li></ul>',
    pageMedia: `<p>Screenshots and videos of gears-nx running on the Switch will be here soon. Meanwhile, you can find videos on ${link(YOUTUBE, 'YouTube')}.</p>`,
    pageDisclaimer:
      `<ul><li><strong>gears-nx is a community-made port.</strong> It is built on ${B} (ChanseyIsTheBest), the ${RX} SDK ` +
      `and the ${DK} renderer, adapted to Nintendo Switch.</li><li><strong>This port is free.</strong> Selling it is not ` +
      'allowed. If you paid for it or for having it installed, you were scammed.</li><li><strong>Packages shared with the ' +
      'game already inside do not come from this project</strong>, and sharing the game like that is illegal. This page ' +
      'never does that: you must provide your own copy.</li><li><strong>Gears of War is a trademark of Microsoft.</strong> ' +
      'This project is <strong>not affiliated with Epic Games, Microsoft or Nintendo</strong>.</li></ul>' +
      `<p><strong>Official sources:</strong> only this page and the ${link(REPO, 'gears-nx')} repository on GitHub.</p>`,
    navPorts: 'My ports',
    pagePorts: myPorts(`My other ports to Nintendo Switch, each with its web installer:`, 'GitHub repository', 'Web installer'),
    spzIntro:
      `<strong>Switch Port Zone</strong> is a Discord server made by ${link(CHANSEY, 'ChanseyIsTheBest')} about ports to ` +
      'Nintendo Switch. There you will find more ports, guides on how to make ports and people who make them, ready to help.',
    spzRules: 'Server rules',
    spzRule1: 'English only.',
    spzRule2: 'No bullying or trolling.',
    spzRule3: '<strong>No piracy.</strong>',
    spzRule4: 'Use each channel for its purpose: for example, ask for ports in #request-ports.',
    spzRule5: 'No self-promotion (your YouTube channel, your Discord server, Ko-fi, PayPal, etc.) without permission.',
    spzRule6: 'No spam.',
    spzRule7: 'Respect every member, as well as the admins and moderators.',
    spzRule8: 'No alt accounts.',
    spzPiracy:
      '<strong>Piracy is not allowed, in any form.</strong> Do not share or ask for links to download games. Use only the ' +
      'games you dumped from your own discs.',
    spzPrompts:
      `<h3>Do you want to make a port from Xbox 360 to Nintendo Switch?</h3><p>Use ${link(PROMPT_PORT, 'this prompt')}.</p><h3>Do you already have a port from Xbox 360 to Nintendo Switch and want to improve its performance?</h3><p>Use ${link(PROMPT_REBASE, 'this other prompt')}.</p>`,
    spzJoin: 'Join Switch Port Zone',
    crStevens: '<strong>StevensND</strong>: gears-nx, the port to Nintendo Switch, and this page.',
    crBase: `<strong>ChanseyIsTheBest</strong>: ${B}, the base this port is built on, and the web installer this page comes from.`,
    crRexglue: `${RX}: the Xbox 360 recompilation SDK the base uses.`,
    crRenut: `<strong>masterspike52</strong>: ${RN}, the renderer whose shader chain this page runs.`,
    crDevkit: `<strong>fincs</strong> and ${link('https://devkitpro.org', 'devkitPro')}: deko3d, uam, libnx and the tools to make Switch homebrew.`,
    crLibs: '<strong>XenosRecomp</strong>, <strong>DirectXShaderCompiler</strong>, <strong>SPIRV-Cross</strong>, <strong>Pyodide</strong>, <strong>LZ4</strong> and <strong>libmspack</strong>: the tools this page runs (see NOTICES.md).',
    crFont: '<strong>CGF Locust Resistance</strong> (Chris Garrett), free font from dafont.com: the font of the title.',
    crMicrosoft: '<strong>Epic Games</strong> and <strong>Microsoft</strong>: Gears of War. gears-nx is an unofficial fan project.',
  },

  es: {
    forwarderShotAlt: 'La pantalla Crear forwarder de Sphaira para Gears Of War, con el Espacio de direcciones en 39 bits.',
    menuTitle: 'Menú',
    menuOpen: 'Abrir el menú',
    menuClose: 'Cerrar el menú',
    menuInstaller: 'Instalador',
    menuHelp: 'Ayuda',
    menuAbout: 'Sobre gears-nx',
    menuLinks: 'Enlaces',
    menuDisclaimer: 'Aviso',
    menuCredits: 'Créditos',
    navHowto: 'Cómo usar el instalador',
    navRequirements: 'Requisitos',
    navControls: 'Controles',
    navFaq: 'Preguntas frecuentes',
    navTrouble: 'Solución de problemas',
    navReport: 'Informar de un fallo',
    navNews: 'Registro de cambios',
    navMedia: 'Capturas y vídeos',
    helpButton: 'Ayuda',
    languageBar: 'Idioma',
    backToSteps: 'Volver al instalador',
    lead:
      'Crea el paquete de <strong>Nintendo Switch</strong> de <strong>Gears of War</strong> a partir de tu propia copia de ' +
      '<strong>Xbox 360</strong>. <span class="line">Todo se hace en <strong>este navegador</strong>: no se sube nada.</span><br>' +
      `El port se basa en ${B}, de <strong>ChanseyIsTheBest</strong>, con el SDK ${RX} y el renderer ${DK}.`,
    step1: '1. Elige los archivos del juego',
    gameName: 'Gears of War · disco de Xbox 360',
    updateName: 'Title update 5',
    chooseIso: 'Imagen de disco (.iso)',
    chooseFolder: 'Carpeta extraída',
    choosePackage: 'Paquete de la actualización',
    regionName: 'Región',
    regionSpain: 'España',
    regionLatam: 'Latinoamérica',
    regionChosen: 'Español de <strong>{region}</strong> (voces y textos), ya puesto en el <code>gears.toml</code>. No afecta a otros idiomas.',
    gameNotChosen: 'Sin elegir. El disco como <code>.iso</code>, o la carpeta donde lo extrajiste (con <code>default.xex</code> y <code>WarGame/</code>).',
    updateNotChosen: 'Sin elegir. El paquete <code>LIVE</code> de la title update 5, la carpeta que lo contiene, o la carpeta donde la extrajiste (con <code>default.xexp</code>).',
    ownCopy:
      '<span class="own"><strong>Importante:</strong> necesitas tu propia copia, volcada desde tu consola: el <strong>disco de Xbox 360</strong> ' +
      'de Gears of War <strong>y su title update 5</strong>.</span><span class="shas"><span class="sha">SHA-256 del <code>.iso</code> correcto: ' + ISO_SHA + '</span>' +
      '<span class="sha">' + 'SHA-256 del <code>default.xex</code> correcto: ' + XEX_SHA + '</span>' +
      '<span class="sha">' + 'SHA-256 del <code>default.xexp</code> correcto: ' + XEXP_SHA + '</span></span>',
    step2: '2. Crea el paquete',
    step2First: 'Si instalas el juego por primera vez, usa:',
    create: 'Crear gears-nx.zip',
    step2Update: 'Si el juego ya está instalado y solo quieres actualizarlo (el programa del juego y su gears.toml; tus shaders y partidas se quedan como están), usa:',
    createUpdate: 'Crear gears-nx-update.zip',
    step2Needs: 'Los dos piden el disco y la title update del paso 1: el completo hace los shaders con ellos; el de actualización solo los comprueba.',
    step3: '3. Cópialo a la Switch',
    step3Extract:
      'Descomprime el <code>.zip</code> descargado en la <strong>raíz de la tarjeta SD</strong>: crea ' +
      '<code>switch/gears-nx/</code>. Al actualizar, copia ahí los dos archivos del zip de actualización.',
    step3Start:
      'Abre el juego con el forwarder <strong>Gears Of War</strong> desde el menú HOME. Si aún no lo tienes, créalo en ' +
      `${SPHAIRA}: busca el juego, pulsa X, elige <strong>Instalar Forwarder</strong>, pon <strong>Espacio de ` +
      'direcciones</strong> en <strong>39 bits</strong> y elige <strong>Crear forwarder</strong>.',
    step3Shaders: 'Los shaders ya van en el paquete: el primer arranque solo los carga, no los compila.',
    filesChosen: '{what}: {count} archivos, {size}',
    checkingXex: 'Comprobando default.xex...',
    noXex: 'No hay default.xex: elige la carpeta donde extrajiste el disco, o la imagen de disco.',
    unsupportedXex: 'Este default.xex no es uno que admita esta versión. Su SHA-256: {hash}',
    missingFiles: 'Faltan archivos ({list}): elige el juego extraído completo.',
    gameSupported: 'Gears of War ({edition}), compatible.',
    notIso: '{name} no es una imagen de disco de Xbox 360.',
    checkingUpdate: 'Comprobando la actualización...',
    noUpdateRelease: 'Esta versión no usa ninguna title update.',
    updateSupported: 'Title update 5, compatible.',
    shaXex: 'SHA-256 de default.xex',
    shaIso: 'SHA-256 del .iso',
    shaXexp: 'SHA-256 de default.xexp',
    shaWorking: 'calculando… {percent} %',
    shaRight: '✓ correcto',
    shaOther: 'distinto del de referencia (otro volcado: vale igual, porque default.xex es compatible)',
    shaMake: 'calcular',
    notPackage: '{name} no es un paquete de Xbox 360: elige el archivo de la actualización (un paquete LIVE, con un nombre como TU_...).',
    noXexp: 'En esta carpeta no hay default.xexp ni ningún paquete de actualización.',
    noStreaming: 'Este navegador no puede hacer la descarga por partes (no tiene service workers). Usa Chrome, Edge o Firefox actualizados.',
    preparing: 'Preparando...',
    working: 'Creando {name}...',
    downloadStarted: 'Descarga iniciada: {name}, unos {size}. Deja esta página abierta hasta que termine.',
    ready: '{name} está listo.',
    finished: 'Terminado en {seconds} s: {name} ocupa {size}.',
    failed: 'No ha funcionado.',
    error: 'Error: {message}',
    sourceCode: 'Código fuente',
    signature: 'un proyecto de StevensND',
    legal:
      'Gears of War es una marca comercial de Microsoft Corporation. La imagen de fondo es © Microsoft Corporation y Epic Games. Xbox 360 es una marca de Microsoft; Nintendo Switch es ' +
      'una marca de Nintendo. gears-nx es un proyecto no oficial hecho por fans, sin relación con Epic Games, Microsoft ni ' +
      'Nintendo, ni respaldado o patrocinado por ellas. Este sitio no aloja ni distribuye datos del juego ni shaders: tus ' +
      'archivos solo se leen dentro de tu navegador, nunca se suben, y todo se genera en tu propio ordenador. Necesitas tu ' +
      'propia copia del juego obtenida legalmente.',
    pageHowto:
      '<h3>Antes de empezar</h3><ul><li>Vuelca tu disco de Xbox 360 de Gears of War como <code>.iso</code>, o extráelo a ' +
      'una carpeta (debe tener <code>default.xex</code> y <code>WarGame/</code>).</li><li>Saca la title update 5 de la ' +
      'misma consola: el paquete <code>LIVE</code> (con un nombre como <code>TU_...</code>) o la carpeta donde la ' +
      'extrajiste.</li><li>Usa Chrome, Edge o Firefox actualizados en un ordenador. Crear el paquete lleva un rato: los ' +
      'shaders se compilan con todos los núcleos de tu ordenador.</li></ul>' +
      '<h3>Paso a paso</h3><ol><li>En el paso 1, elige el disco (imagen o carpeta). Su fila se pone en verde cuando es ' +
      'compatible.</li><li>Elige la title update 5 en la segunda fila.</li><li>En el paso 2, elige <strong>Crear ' +
      'gears-nx.zip</strong> la primera vez, o <strong>Crear gears-nx-update.zip</strong> para actualizar un juego ya ' +
      'instalado. El zip se descarga mientras se crea: deja la página abierta hasta que termine.</li><li>Descomprime el zip ' +
      'en la raíz de la SD y abre el juego con el forwarder Gears Of War.</li></ol>',
    pageRequirements:
      '<h3>Qué necesitas</h3><ul><li>Una Nintendo Switch que pueda ejecutar homebrew, con un firmware personalizado como ' +
      '<strong>Atmosphère</strong>.</li><li>Tu propio <strong>disco de Xbox 360 de Gears of War</strong> y su ' +
      '<strong>title update 5</strong>, volcados desde tu consola.</li><li>Espacio libre en la SD para todo el juego ' +
      '(varios GB), y el mismo espacio en tu ordenador para el zip.</li><li>Un ordenador con un navegador actualizado.</li></ul>' +
      '<h3>Cómo abrirlo</h3><p>Con el forwarder <strong>Gears Of War</strong> creado en Sphaira con <strong>Espacio de ' +
      'direcciones</strong> en <strong>39 bits</strong>, desde el menú HOME.</p>',
    pageControls:
      '<p>El mando de la Switch funciona como un mando de Xbox 360, con cada botón por su letra: la A de la Switch es la A de Xbox.</p>' +
      controls(['Xbox 360', 'Switch', 'Acción'], { 'Left stick': 'Stick izquierdo', 'Right stick': 'Stick derecho', 'D-pad': 'Cruceta' },
        ['Moverse', 'Cámara', 'Apuntar', 'Disparar', 'Cobertura, carrera, esquivar', 'Cuerpo a cuerpo',
          'Recargar, usar, recoger', 'Mirar el punto de interés', 'Pantalla táctica', 'Recarga activa', 'Elegir arma',
          'Pausa', 'Objetivos']) +
      `<h3>Giroscopio</h3><p>También puedes apuntar moviendo el mando (giroscopio). Viene <strong>desactivado</strong> de serie: actívalo en las opciones de mando del propio juego, en la fila <strong>GIROSCOPIO</strong> (debajo de Gatillos), o en <code>switch/gears-nx/gears.toml</code> con <code>gears_gyro_aiming = "aim"</code> (mientras mantienes ZL) o <code>"always"</code> (siempre).</p>`,
    pageFaq:
      '<h3>¿Por qué necesito mi propia copia?</h3><p>Esta página no aloja ni envía ninguna parte del juego: crea el paquete ' +
      'a partir de la copia que tienes, dentro de tu navegador.</p><h3>¿Qué edición sirve?</h3><p>Solo el <strong>disco de ' +
      'Xbox 360</strong> con la <strong>title update 5</strong>. La página comprueba los dos y te avisa si un archivo no es ' +
      'el correcto.</p><h3>¿Se sube algo?</h3><p>No. Tus archivos solo se leen en tu navegador y el zip se guarda ' +
      'directamente en tu ordenador.</p><h3>¿Cómo actualizo?</h3><p>Crea <code>gears-nx-update.zip</code> en esta página y ' +
      'copia sus dos archivos en <code>switch/gears-nx/</code>, reemplazando los que ya estén. Lleva el programa nuevo y su <code>gears.toml</code> (tus ajustes vuelven a los de serie); los shaders y las partidas que ya tienes en la consola se quedan como están.</p><h3>¿Qué son los shaders?</h3><p>Pequeños programas para la GPU. Esta página los ' +
      'crea a partir de los archivos de tu juego y los compila para la Switch mientras hace el paquete, así que el primer ' +
      'arranque solo los carga.</p><h3>¿Dónde están los ajustes?</h3><p>El juego escribe ' +
      '<code>switch/gears-nx/gears.toml</code> en su primer arranque.</p>' +
      '<h3>¿Por qué sale «Disc Read Error»?</h3><p>El juego no ha podido leer uno de sus archivos: falta o está incompleto. Pasa cuando el juego se monta a mano (solo la NRO de Releases con archivos de otro sitio, o sin la carpeta <code>update/</code> de la title update 5) o cuando el zip no se descomprime o no se copia entero a la SD. Mira <a href="#troubleshooting">Solución de problemas</a>.</p>' +
      `<h3>¿Quieres hacer un port de Xbox 360 a Nintendo Switch?</h3><p>Usa ${link(PROMPT_PORT, 'este prompt')}.</p><h3>¿Tienes un port de Xbox 360 a Nintendo Switch ya hecho y quieres mejorar su rendimiento?</h3><p>Usa ${link(PROMPT_REBASE, 'este otro prompt')}.</p>`,
    pageTrouble:
      '<h3>La página no acepta mi disco</h3><p>Necesita el disco de Xbox 360 completo: un <code>.iso</code> o la carpeta ' +
      'extraída entera. Otras ediciones y copias incompletas se rechazan, y la página dice qué falta.</p>' +
      '<h3>La página no acepta mi actualización</h3><p>Tiene que ser la title update 5 del mismo juego: su paquete ' +
      '<code>LIVE</code>, o la carpeta con <code>default.xexp</code>.</p><h3>La descarga se detiene</h3><p>Deja la página ' +
      'abierta y el ordenador encendido hasta que termine, y comprueba que hay espacio libre para el zip.</p>' +
      '<h3>El juego no arranca</h3><p>Comprueba que <code>switch/gears-nx/</code> está en la raíz de la SD y que el ' +
      'forwarder tiene el <strong>Espacio de direcciones</strong> en <strong>39 bits</strong>.</p><h3>«Disc Read Error» al cargar</h3><p>Falta un archivo del juego o está dañado. Vuelve a crear <code>gears-nx.zip</code> en esta página con tu disco y la title update 5, y descomprímelo entero en la raíz de la SD dejando que reemplace los archivos que ya estén; no uses solo la NRO de Releases. Si sigue pasando, añade <code>log_level = "warning"</code> y <code>log_file_writer = true</code> a <code>switch/gears-nx/gears.toml</code>, repítelo y manda los archivos de <code>switch/gears-nx/logs/rex/</code> con ' + link(ISSUES, 'tu reporte') + '.</p><p>¿Otra cosa? Mira ' +
      '<a href="#report">Informar de un fallo</a>.</p>',
    pageReport:
      `<p>¿Has encontrado un fallo? Abre una incidencia en ${link(ISSUES, 'GitHub')}. Incluye:</p><ul><li>La versión de ` +
      'gears-nx que instalaste.</li><li>Si juegas en el dock o en modo portátil.</li><li>Qué estabas haciendo justo antes ' +
      'del problema, y si vuelve a pasar.</li><li>Los archivos de <code>switch/gears-nx/logs/</code>, si los hay.</li>' +
      '<li>Una foto o un vídeo, si es algo que se ve o se oye.</li></ul>',
    pageNews: '<h3>1.0.1</h3><ul><li>Cooperativo a pantalla partida: pulsa <strong>Y en el segundo mando</strong> para conectar al jugador 2. Hasta entonces, cualquier mando maneja al jugador 1.</li><li>Giroscopio: corregido el giro izquierda-derecha con el mando Pro, opción nueva para invertirlo y, a pantalla partida, cada jugador apunta con su propio mando.</li><li>Español latino (opción Región, bajo Idioma).</li><li>Correcciones y mejoras de rendimiento de renut_nx_ultimate_base.</li></ul><h3>1.0.0</h3><ul><li>Primera versión: port nativo de <strong>Gears of War</strong> (Xbox 360, title update 5) a Nintendo Switch.</li><li>Esta página crea el paquete completo en tu navegador, shaders incluidos.</li></ul>',
    pageMedia: `<p>Pronto habrá aquí capturas y vídeos de gears-nx en la Switch. Mientras tanto, puedes ver vídeos en ${link(YOUTUBE, 'YouTube')}.</p>`,
    pageDisclaimer:
      `<ul><li><strong>gears-nx es un port hecho por la comunidad.</strong> Se basa en ${B} (ChanseyIsTheBest), el SDK ${RX} ` +
      `y el renderer ${DK}, adaptados a Nintendo Switch.</li><li><strong>Este port es gratuito.</strong> No se permite ` +
      'venderlo. Si has pagado por él o por que te lo instalen, te han estafado.</li><li><strong>Los paquetes que se ' +
      'comparten con el juego ya dentro no vienen de este proyecto</strong>, y compartir el juego así es ilegal. Esta ' +
      'página nunca lo hace: tienes que aportar tu propia copia.</li><li><strong>Gears of War es una marca de ' +
      'Microsoft.</strong> Este proyecto <strong>no tiene relación con Epic Games, Microsoft ni Nintendo</strong>.</li></ul>' +
      `<p><strong>Fuentes oficiales:</strong> solo esta página y el repositorio ${link(REPO, 'gears-nx')} de GitHub.</p>`,
    navPorts: 'Mis ports',
    pagePorts: myPorts(`Mis otros ports a Nintendo Switch, cada uno con su instalador web:`, 'Repositorio en GitHub', 'Instalador web'),
    spzIntro:
      `<strong>Switch Port Zone</strong> es un servidor de Discord creado por ${link(CHANSEY, 'ChanseyIsTheBest')} sobre ` +
      'ports a Nintendo Switch. Allí encontrarás más ports, guías para hacer ports y gente que los hace, dispuesta a ayudar.',
    spzRules: 'Normas del servidor',
    spzRule1: 'Solo en inglés.',
    spzRule2: 'Nada de acoso ni de trolear.',
    spzRule3: '<strong>Nada de piratería.</strong>',
    spzRule4: 'Usa cada canal para lo que es: por ejemplo, pide ports en #request-ports.',
    spzRule5: 'Nada de autopromoción (tu canal de YouTube, tu servidor de Discord, Ko-fi, PayPal, etc.) sin permiso.',
    spzRule6: 'Nada de spam.',
    spzRule7: 'Respeta a todos los miembros, así como a los administradores y moderadores.',
    spzRule8: 'Nada de multicuentas.',
    spzPiracy:
      '<strong>La piratería no está permitida de ninguna forma.</strong> No compartas ni pidas enlaces para descargar ' +
      'juegos. Usa solo los juegos que hayas volcado de tus propios discos.',
    spzPrompts:
      `<h3>¿Quieres hacer un port de Xbox 360 a Nintendo Switch?</h3><p>Usa ${link(PROMPT_PORT, 'este prompt')}.</p><h3>¿Tienes un port de Xbox 360 a Nintendo Switch ya hecho y quieres mejorar su rendimiento?</h3><p>Usa ${link(PROMPT_REBASE, 'este otro prompt')}.</p>`,
    spzJoin: 'Unirse a Switch Port Zone',
    crStevens: '<strong>StevensND</strong>: gears-nx, el port a Nintendo Switch, y esta página.',
    crBase: `<strong>ChanseyIsTheBest</strong>: ${B}, la base de este port, y el instalador web del que sale esta página.`,
    crRexglue: `${RX}: el SDK de recompilación de Xbox 360 que usa la base.`,
    crRenut: `<strong>masterspike52</strong>: ${RN}, el renderer cuya cadena de shaders ejecuta esta página.`,
    crDevkit: `<strong>fincs</strong> y ${link('https://devkitpro.org', 'devkitPro')}: deko3d, uam, libnx y las herramientas para hacer homebrew de Switch.`,
    crLibs: '<strong>XenosRecomp</strong>, <strong>DirectXShaderCompiler</strong>, <strong>SPIRV-Cross</strong>, <strong>Pyodide</strong>, <strong>LZ4</strong> y <strong>libmspack</strong>: las herramientas que ejecuta esta página (ver NOTICES.md).',
    crFont: '<strong>CGF Locust Resistance</strong> (Chris Garrett), fuente gratuita de dafont.com: la tipografía del título.',
    crMicrosoft: '<strong>Epic Games</strong> y <strong>Microsoft</strong>: Gears of War. gears-nx es un proyecto no oficial hecho por fans.',
  },

  'es-MX': {
    forwarderShotAlt: 'La pantalla Crear forwarder de Sphaira para Gears Of War, con el Espacio de direcciones en 39 bits.',
    menuTitle: 'Menú',
    menuOpen: 'Abrir el menú',
    menuClose: 'Cerrar el menú',
    menuInstaller: 'Instalador',
    menuHelp: 'Ayuda',
    menuAbout: 'Sobre gears-nx',
    menuLinks: 'Enlaces',
    menuDisclaimer: 'Aviso',
    menuCredits: 'Créditos',
    navHowto: 'Cómo usar el instalador',
    navRequirements: 'Requisitos',
    navControls: 'Controles',
    navFaq: 'Preguntas frecuentes',
    navTrouble: 'Solución de problemas',
    navReport: 'Informar de un fallo',
    navNews: 'Registro de cambios',
    navMedia: 'Capturas y videos',
    helpButton: 'Ayuda',
    languageBar: 'Idioma',
    backToSteps: 'Volver al instalador',
    lead:
      'Crea el paquete de <strong>Nintendo Switch</strong> de <strong>Gears of War</strong> a partir de tu propia copia de ' +
      '<strong>Xbox 360</strong>. <span class="line">Todo se hace en <strong>este navegador</strong>: no se sube nada.</span><br>' +
      `El port se basa en ${B}, de <strong>ChanseyIsTheBest</strong>, con el SDK ${RX} y el renderer ${DK}.`,
    step1: '1. Elige los archivos del juego',
    gameName: 'Gears of War · disco de Xbox 360',
    updateName: 'Title update 5',
    chooseIso: 'Imagen de disco (.iso)',
    chooseFolder: 'Carpeta extraída',
    choosePackage: 'Paquete de la actualización',
    regionName: 'Región',
    regionSpain: 'España',
    regionLatam: 'Latinoamérica',
    regionChosen: 'Español de <strong>{region}</strong> (voces y textos), ya puesto en el <code>gears.toml</code>. No afecta a otros idiomas.',
    gameNotChosen: 'Sin elegir. El disco como <code>.iso</code>, o la carpeta donde lo extrajiste (con <code>default.xex</code> y <code>WarGame/</code>).',
    updateNotChosen: 'Sin elegir. El paquete <code>LIVE</code> de la title update 5, la carpeta que lo contiene, o la carpeta donde la extrajiste (con <code>default.xexp</code>).',
    ownCopy:
      '<span class="own"><strong>Importante:</strong> necesitas tu propia copia, volcada desde tu consola: el <strong>disco de Xbox 360</strong> ' +
      'de Gears of War <strong>y su title update 5</strong>.</span><span class="shas"><span class="sha">SHA-256 del <code>.iso</code> correcto: ' + ISO_SHA + '</span>' +
      '<span class="sha">' + 'SHA-256 del <code>default.xex</code> correcto: ' + XEX_SHA + '</span>' +
      '<span class="sha">' + 'SHA-256 del <code>default.xexp</code> correcto: ' + XEXP_SHA + '</span></span>',
    step2: '2. Crea el paquete',
    step2First: 'Si instalas el juego por primera vez, usa:',
    create: 'Crear gears-nx.zip',
    step2Update: 'Si el juego ya está instalado y solo quieres actualizarlo (el programa del juego y su gears.toml; tus shaders y partidas se quedan como están), usa:',
    createUpdate: 'Crear gears-nx-update.zip',
    step2Needs: 'Los dos piden el disco y la title update del paso 1: el completo hace los shaders con ellos; el de actualización solo los comprueba.',
    step3: '3. Cópialo a la Switch',
    step3Extract:
      'Descomprime el <code>.zip</code> descargado en la <strong>raíz de la tarjeta SD</strong>: crea ' +
      '<code>switch/gears-nx/</code>. Al actualizar, copia ahí los dos archivos del zip de actualización.',
    step3Start:
      'Abre el juego con el forwarder <strong>Gears Of War</strong> desde el menú HOME. Si aún no lo tienes, créalo en ' +
      `${SPHAIRA}: busca el juego, presiona X, elige <strong>Instalar Forwarder</strong>, pon <strong>Espacio de ` +
      'direcciones</strong> en <strong>39 bits</strong> y elige <strong>Crear forwarder</strong>.',
    step3Shaders: 'Los shaders ya van en el paquete: el primer arranque solo los carga, no los compila.',
    filesChosen: '{what}: {count} archivos, {size}',
    checkingXex: 'Comprobando default.xex...',
    noXex: 'No hay default.xex: elige la carpeta donde extrajiste el disco, o la imagen de disco.',
    unsupportedXex: 'Este default.xex no es uno que admita esta versión. Su SHA-256: {hash}',
    missingFiles: 'Faltan archivos ({list}): elige el juego extraído completo.',
    gameSupported: 'Gears of War ({edition}), compatible.',
    notIso: '{name} no es una imagen de disco de Xbox 360.',
    checkingUpdate: 'Comprobando la actualización...',
    noUpdateRelease: 'Esta versión no usa ninguna title update.',
    updateSupported: 'Title update 5, compatible.',
    shaXex: 'SHA-256 de default.xex',
    shaIso: 'SHA-256 del .iso',
    shaXexp: 'SHA-256 de default.xexp',
    shaWorking: 'calculando… {percent} %',
    shaRight: '✓ correcto',
    shaOther: 'distinto del de referencia (otro volcado: vale igual, porque default.xex es compatible)',
    shaMake: 'calcular',
    notPackage: '{name} no es un paquete de Xbox 360: elige el archivo de la actualización (un paquete LIVE, con un nombre como TU_...).',
    noXexp: 'En esta carpeta no hay default.xexp ni ningún paquete de actualización.',
    noStreaming: 'Este navegador no puede hacer la descarga por partes (no tiene service workers). Usa Chrome, Edge o Firefox actualizados.',
    preparing: 'Preparando...',
    working: 'Creando {name}...',
    downloadStarted: 'Descarga iniciada: {name}, unos {size}. Deja esta página abierta hasta que termine.',
    ready: '{name} está listo.',
    finished: 'Terminado en {seconds} s: {name} ocupa {size}.',
    failed: 'No ha funcionado.',
    error: 'Error: {message}',
    sourceCode: 'Código fuente',
    signature: 'un proyecto de StevensND',
    legal:
      'Gears of War es una marca comercial de Microsoft Corporation. La imagen de fondo es © Microsoft Corporation y Epic Games. Xbox 360 es una marca de Microsoft; Nintendo Switch es ' +
      'una marca de Nintendo. gears-nx es un proyecto no oficial hecho por fans, sin relación con Epic Games, Microsoft ni ' +
      'Nintendo, ni respaldado o patrocinado por ellas. Este sitio no aloja ni distribuye datos del juego ni shaders: tus ' +
      'archivos solo se leen dentro de tu navegador, nunca se suben, y todo se genera en tu propia computadora. Necesitas tu ' +
      'propia copia del juego obtenida legalmente.',
    pageHowto:
      '<h3>Antes de empezar</h3><ul><li>Vuelca tu disco de Xbox 360 de Gears of War como <code>.iso</code>, o extráelo a ' +
      'una carpeta (debe tener <code>default.xex</code> y <code>WarGame/</code>).</li><li>Saca la title update 5 de la ' +
      'misma consola: el paquete <code>LIVE</code> (con un nombre como <code>TU_...</code>) o la carpeta donde la ' +
      'extrajiste.</li><li>Usa Chrome, Edge o Firefox actualizados en una computadora. Crear el paquete lleva un rato: los ' +
      'shaders se compilan con todos los núcleos de tu computadora.</li></ul>' +
      '<h3>Paso a paso</h3><ol><li>En el paso 1, elige el disco (imagen o carpeta). Su fila se pone en verde cuando es ' +
      'compatible.</li><li>Elige la title update 5 en la segunda fila.</li><li>En el paso 2, elige <strong>Crear ' +
      'gears-nx.zip</strong> la primera vez, o <strong>Crear gears-nx-update.zip</strong> para actualizar un juego ya ' +
      'instalado. El zip se descarga mientras se crea: deja la página abierta hasta que termine.</li><li>Descomprime el zip ' +
      'en la raíz de la SD y abre el juego con el forwarder Gears Of War.</li></ol>',
    pageRequirements:
      '<h3>Qué necesitas</h3><ul><li>Una Nintendo Switch que pueda ejecutar homebrew, con un firmware personalizado como ' +
      '<strong>Atmosphère</strong>.</li><li>Tu propio <strong>disco de Xbox 360 de Gears of War</strong> y su ' +
      '<strong>title update 5</strong>, volcados desde tu consola.</li><li>Espacio libre en la SD para todo el juego ' +
      '(varios GB), y el mismo espacio en tu computadora para el zip.</li><li>Una computadora con un navegador actualizado.</li></ul>' +
      '<h3>Cómo abrirlo</h3><p>Con el forwarder <strong>Gears Of War</strong> creado en Sphaira con <strong>Espacio de ' +
      'direcciones</strong> en <strong>39 bits</strong>, desde el menú HOME.</p>',
    pageControls:
      '<p>El control de la Switch funciona como un control de Xbox 360, con cada botón por su letra: la A de la Switch es la A de Xbox.</p>' +
      controls(['Xbox 360', 'Switch', 'Acción'], { 'Left stick': 'Palanca izquierda', 'Right stick': 'Palanca derecha', 'D-pad': 'Cruz direccional' },
        ['Moverse', 'Cámara', 'Apuntar', 'Disparar', 'Cobertura, carrera, esquivar', 'Cuerpo a cuerpo',
          'Recargar, usar, recoger', 'Mirar el punto de interés', 'Pantalla táctica', 'Recarga activa', 'Elegir arma',
          'Pausa', 'Objetivos']) +
      `<h3>Giroscopio</h3><p>También puedes apuntar moviendo el control (giroscopio). Viene <strong>desactivado</strong> de fábrica: actívalo en las opciones de control del propio juego, en la fila <strong>GIROSCOPIO</strong> (debajo de Gatillos), o en <code>switch/gears-nx/gears.toml</code> con <code>gears_gyro_aiming = "aim"</code> (mientras mantienes ZL) o <code>"always"</code> (siempre).</p>`,
    pageFaq:
      '<h3>¿Por qué necesito mi propia copia?</h3><p>Esta página no aloja ni envía ninguna parte del juego: crea el paquete ' +
      'a partir de la copia que tienes, dentro de tu navegador.</p><h3>¿Qué edición sirve?</h3><p>Solo el <strong>disco de ' +
      'Xbox 360</strong> con la <strong>title update 5</strong>. La página comprueba los dos y te avisa si un archivo no es ' +
      'el correcto.</p><h3>¿Se sube algo?</h3><p>No. Tus archivos solo se leen en tu navegador y el zip se guarda ' +
      'directamente en tu computadora.</p><h3>¿Cómo actualizo?</h3><p>Crea <code>gears-nx-update.zip</code> en esta página y ' +
      'copia sus dos archivos en <code>switch/gears-nx/</code>, reemplazando los que ya estén. Lleva el programa nuevo y su <code>gears.toml</code> (tus ajustes vuelven a los de serie); los shaders y las partidas que ya tienes en la consola se quedan como están.</p><h3>¿Qué son los shaders?</h3><p>Pequeños programas para la GPU. Esta página los ' +
      'crea a partir de los archivos de tu juego y los compila para la Switch mientras hace el paquete, así que el primer ' +
      'arranque solo los carga.</p><h3>¿Dónde están los ajustes?</h3><p>El juego escribe ' +
      '<code>switch/gears-nx/gears.toml</code> en su primer arranque.</p>' +
      '<h3>¿Por qué sale «Disc Read Error»?</h3><p>El juego no ha podido leer uno de sus archivos: falta o está incompleto. Pasa cuando el juego se monta a mano (solo la NRO de Releases con archivos de otro sitio, o sin la carpeta <code>update/</code> de la title update 5) o cuando el zip no se descomprime o no se copia entero a la SD. Mira <a href="#troubleshooting">Solución de problemas</a>.</p>' +
      `<h3>¿Quieres hacer un port de Xbox 360 a Nintendo Switch?</h3><p>Usa ${link(PROMPT_PORT, 'este prompt')}.</p><h3>¿Tienes un port de Xbox 360 a Nintendo Switch ya hecho y quieres mejorar su rendimiento?</h3><p>Usa ${link(PROMPT_REBASE, 'este otro prompt')}.</p>`,
    pageTrouble:
      '<h3>La página no acepta mi disco</h3><p>Necesita el disco de Xbox 360 completo: un <code>.iso</code> o la carpeta ' +
      'extraída entera. Otras ediciones y copias incompletas se rechazan, y la página dice qué falta.</p>' +
      '<h3>La página no acepta mi actualización</h3><p>Tiene que ser la title update 5 del mismo juego: su paquete ' +
      '<code>LIVE</code>, o la carpeta con <code>default.xexp</code>.</p><h3>La descarga se detiene</h3><p>Deja la página ' +
      'abierta y la computadora encendida hasta que termine, y comprueba que hay espacio libre para el zip.</p>' +
      '<h3>El juego no arranca</h3><p>Comprueba que <code>switch/gears-nx/</code> está en la raíz de la SD y que el ' +
      'forwarder tiene el <strong>Espacio de direcciones</strong> en <strong>39 bits</strong>.</p><h3>«Disc Read Error» al cargar</h3><p>Falta un archivo del juego o está dañado. Vuelve a crear <code>gears-nx.zip</code> en esta página con tu disco y la title update 5, y descomprímelo entero en la raíz de la SD dejando que reemplace los archivos que ya estén; no uses solo la NRO de Releases. Si sigue pasando, añade <code>log_level = "warning"</code> y <code>log_file_writer = true</code> a <code>switch/gears-nx/gears.toml</code>, repítelo y manda los archivos de <code>switch/gears-nx/logs/rex/</code> con ' + link(ISSUES, 'tu reporte') + '.</p><p>¿Otra cosa? Mira ' +
      '<a href="#report">Informar de un fallo</a>.</p>',
    pageReport:
      `<p>¿Has encontrado un fallo? Abre una incidencia en ${link(ISSUES, 'GitHub')}. Incluye:</p><ul><li>La versión de ` +
      'gears-nx que instalaste.</li><li>Si juegas en el dock o en modo portátil.</li><li>Qué estabas haciendo justo antes ' +
      'del problema, y si vuelve a pasar.</li><li>Los archivos de <code>switch/gears-nx/logs/</code>, si los hay.</li>' +
      '<li>Una foto o un video, si es algo que se ve o se oye.</li></ul>',
    pageNews: '<h3>1.0.1</h3><ul><li>Cooperativo a pantalla partida: pulsa <strong>Y en el segundo mando</strong> para conectar al jugador 2. Hasta entonces, cualquier mando maneja al jugador 1.</li><li>Giroscopio: corregido el giro izquierda-derecha con el mando Pro, opción nueva para invertirlo y, a pantalla partida, cada jugador apunta con su propio mando.</li><li>Español latino (opción Región, bajo Idioma).</li><li>Correcciones y mejoras de rendimiento de renut_nx_ultimate_base.</li></ul><h3>1.0.0</h3><ul><li>Primera versión: port nativo de <strong>Gears of War</strong> (Xbox 360, title update 5) a Nintendo Switch.</li><li>Esta página crea el paquete completo en tu navegador, shaders incluidos.</li></ul>',
    pageMedia: `<p>Pronto habrá aquí capturas y videos de gears-nx en la Switch. Mientras tanto, puedes ver videos en ${link(YOUTUBE, 'YouTube')}.</p>`,
    pageDisclaimer:
      `<ul><li><strong>gears-nx es un port hecho por la comunidad.</strong> Se basa en ${B} (ChanseyIsTheBest), el SDK ${RX} ` +
      `y el renderer ${DK}, adaptados a Nintendo Switch.</li><li><strong>Este port es gratuito.</strong> No se permite ` +
      'venderlo. Si has pagado por él o por que te lo instalen, te han estafado.</li><li><strong>Los paquetes que se ' +
      'comparten con el juego ya dentro no vienen de este proyecto</strong>, y compartir el juego así es ilegal. Esta ' +
      'página nunca lo hace: tienes que aportar tu propia copia.</li><li><strong>Gears of War es una marca de ' +
      'Microsoft.</strong> Este proyecto <strong>no tiene relación con Epic Games, Microsoft ni Nintendo</strong>.</li></ul>' +
      `<p><strong>Fuentes oficiales:</strong> solo esta página y el repositorio ${link(REPO, 'gears-nx')} de GitHub.</p>`,
    navPorts: 'Mis ports',
    pagePorts: myPorts(`Mis otros ports a Nintendo Switch, cada uno con su instalador web:`, 'Repositorio en GitHub', 'Instalador web'),
    spzIntro:
      `<strong>Switch Port Zone</strong> es un servidor de Discord creado por ${link(CHANSEY, 'ChanseyIsTheBest')} sobre ` +
      'ports a Nintendo Switch. Allí encontrarás más ports, guías para hacer ports y gente que los hace, dispuesta a ayudar.',
    spzRules: 'Normas del servidor',
    spzRule1: 'Solo en inglés.',
    spzRule2: 'Nada de acoso ni de trolear.',
    spzRule3: '<strong>Nada de piratería.</strong>',
    spzRule4: 'Usa cada canal para lo que es: por ejemplo, pide ports en #request-ports.',
    spzRule5: 'Nada de autopromoción (tu canal de YouTube, tu servidor de Discord, Ko-fi, PayPal, etc.) sin permiso.',
    spzRule6: 'Nada de spam.',
    spzRule7: 'Respeta a todos los miembros, así como a los administradores y moderadores.',
    spzRule8: 'Nada de multicuentas.',
    spzPiracy:
      '<strong>La piratería no está permitida de ninguna forma.</strong> No compartas ni pidas enlaces para descargar ' +
      'juegos. Usa solo los juegos que hayas volcado de tus propios discos.',
    spzPrompts:
      `<h3>¿Quieres hacer un port de Xbox 360 a Nintendo Switch?</h3><p>Usa ${link(PROMPT_PORT, 'este prompt')}.</p><h3>¿Tienes un port de Xbox 360 a Nintendo Switch ya hecho y quieres mejorar su rendimiento?</h3><p>Usa ${link(PROMPT_REBASE, 'este otro prompt')}.</p>`,
    spzJoin: 'Unirse a Switch Port Zone',
    crStevens: '<strong>StevensND</strong>: gears-nx, el port a Nintendo Switch, y esta página.',
    crBase: `<strong>ChanseyIsTheBest</strong>: ${B}, la base de este port, y el instalador web del que sale esta página.`,
    crRexglue: `${RX}: el SDK de recompilación de Xbox 360 que usa la base.`,
    crRenut: `<strong>masterspike52</strong>: ${RN}, el renderer cuya cadena de shaders ejecuta esta página.`,
    crDevkit: `<strong>fincs</strong> y ${link('https://devkitpro.org', 'devkitPro')}: deko3d, uam, libnx y las herramientas para hacer homebrew de Switch.`,
    crLibs: '<strong>XenosRecomp</strong>, <strong>DirectXShaderCompiler</strong>, <strong>SPIRV-Cross</strong>, <strong>Pyodide</strong>, <strong>LZ4</strong> y <strong>libmspack</strong>: las herramientas que ejecuta esta página (ver NOTICES.md).',
    crFont: '<strong>CGF Locust Resistance</strong> (Chris Garrett), fuente gratuita de dafont.com: la tipografía del título.',
    crMicrosoft: '<strong>Epic Games</strong> y <strong>Microsoft</strong>: Gears of War. gears-nx es un proyecto no oficial hecho por fans.',
  },

  fr: {
    forwarderShotAlt: "L'écran Create Forwarder de Sphaira pour Gears Of War, avec l'Address Space réglé sur 39-bit.",
    menuTitle: 'Menu',
    menuOpen: 'Ouvrir le menu',
    menuClose: 'Fermer le menu',
    menuInstaller: 'Installateur',
    menuHelp: 'Aide',
    menuAbout: 'À propos',
    menuLinks: 'Liens',
    menuDisclaimer: 'Avertissement',
    menuCredits: 'Crédits',
    navHowto: 'Comment utiliser l\'installateur',
    navRequirements: 'Configuration requise',
    navControls: 'Commandes',
    navFaq: 'FAQ',
    navTrouble: 'Dépannage',
    navReport: 'Signaler un bug',
    navNews: 'Journal des modifications',
    navMedia: 'Captures et vidéos',
    helpButton: 'Aide',
    languageBar: 'Langue',
    backToSteps: 'Retour à l\'installateur',
    lead:
      'Crée le paquet <strong>Nintendo Switch</strong> de <strong>Gears of War</strong> à partir de votre propre copie ' +
      `<strong>Xbox 360</strong>. <span class="line">Tout se fait dans <strong>ce navigateur</strong>${NB}: rien n'est envoyé.</span><br>` +
      `Le portage repose sur ${B} de <strong>ChanseyIsTheBest</strong>, avec le SDK ${RX} et le moteur de rendu ${DK}.`,
    step1: '1. Choisissez les fichiers du jeu',
    gameName: 'Gears of War · disque Xbox 360',
    updateName: 'Title update 5',
    chooseIso: 'Image disque (.iso)',
    chooseFolder: 'Dossier extrait',
    choosePackage: 'Paquet de mise à jour',
    gameNotChosen: 'Pas encore choisi. Le disque en <code>.iso</code>, ou le dossier où il a été extrait (avec <code>default.xex</code> et <code>WarGame/</code>).',
    updateNotChosen: 'Pas encore choisi. Le paquet <code>LIVE</code> de la title update 5, le dossier qui le contient, ou le dossier où elle a été extraite (avec <code>default.xexp</code>).',
    ownCopy:
      `<span class="own"><strong>Important${NB}:</strong> il vous faut votre propre copie, extraite de votre console${NB}: le <strong>disque ` +
      `Xbox 360</strong> de Gears of War <strong>et sa title update 5</strong>.</span><span class="shas"><span class="sha">SHA-256 du bon <code>.iso</code>${NB}: ` + ISO_SHA + '</span>' +
      '<span class="sha">' + `SHA-256 du bon <code>default.xex</code>${NB}: ` + XEX_SHA + '</span>' +
      '<span class="sha">' + `SHA-256 du bon <code>default.xexp</code>${NB}: ` + XEXP_SHA + '</span></span>',
    step2: '2. Créez le paquet',
    step2First: `Si vous installez le jeu pour la première fois, utilisez${NB}:`,
    create: 'Créer gears-nx.zip',
    step2Update: `Si le jeu est déjà installé et que vous voulez seulement le mettre à jour (le programme et son gears.toml${NB}; shaders et sauvegardes restent), utilisez${NB}:`,
    createUpdate: 'Créer gears-nx-update.zip',
    step2Needs: `Les deux demandent le disque et la mise à jour de l'étape 1${NB}: le complet en tire les shaders, la mise à jour les vérifie (quelques secondes).`,
    step3: '3. Copiez-le sur la Switch',
    step3Extract:
      `Décompressez le <code>.zip</code> téléchargé à la <strong>racine de la carte SD</strong>${NB}: il crée ` +
      '<code>switch/gears-nx/</code>. Mise à jour : copiez-y ses deux fichiers.',
    step3Start:
      'Lancez le jeu avec le forwarder <strong>Gears Of War</strong> depuis le menu HOME. Si vous ne l\'avez pas encore, ' +
      `créez-le dans ${SPHAIRA}${NB}: trouvez le jeu, appuyez sur X, choisissez <strong>Install Forwarder</strong>, réglez ` +
      '<strong>Address Space</strong> sur <strong>39-bit</strong> et choisissez <strong>Create Forwarder</strong>.',
    step3Shaders: `Les shaders sont déjà dans le paquet${NB}: le premier lancement les charge seulement, il ne les compile pas.`,
    filesChosen: `{what}${NB}: {count} fichiers, {size}`,
    checkingXex: 'Vérification de default.xex...',
    noXex: `Pas de default.xex${NB}: choisissez le dossier où le disque a été extrait, ou l'image disque.`,
    unsupportedXex: `Ce default.xex n'est pas pris en charge par cette version. Son SHA-256${NB}: {hash}`,
    missingFiles: `Il manque des fichiers ({list})${NB}: choisissez le jeu extrait complet.`,
    gameSupported: 'Gears of War ({edition}), pris en charge.',
    notIso: '{name} n\'est pas une image disque Xbox 360.',
    checkingUpdate: 'Vérification de la mise à jour...',
    noUpdateRelease: 'Cette version n\'utilise aucune title update.',
    updateSupported: 'Title update 5, prise en charge.',
    shaXex: 'SHA-256 de default.xex',
    shaIso: 'SHA-256 du .iso',
    shaXexp: 'SHA-256 de default.xexp',
    shaWorking: 'calcul… {percent} %',
    shaRight: '✓ correct',
    shaOther: 'différent de celui de référence (autre copie : cela fonctionne quand même, default.xex est compatible)',
    shaMake: 'calculer',
    notPackage: `{name} n'est pas un paquet Xbox 360${NB}: choisissez le fichier de la mise à jour (un paquet LIVE, nommé comme TU_...).`,
    noXexp: 'Ni default.xexp ni paquet de mise à jour dans ce dossier.',
    noStreaming: 'Ce navigateur ne peut pas diffuser un téléchargement (pas de service workers). Utilisez Chrome, Edge ou Firefox à jour.',
    preparing: 'Préparation...',
    working: 'Création de {name}...',
    downloadStarted: `Téléchargement lancé${NB}: {name}, environ {size}. Gardez cette page ouverte jusqu'à la fin.`,
    ready: '{name} est prêt.',
    finished: `Terminé en {seconds} s${NB}: {name} fait {size}.`,
    failed: 'Cela n\'a pas fonctionné.',
    error: `Erreur${NB}: {message}`,
    sourceCode: 'Code source',
    signature: 'un projet de StevensND',
    legal:
      `Gears of War est une marque de Microsoft Corporation. L'illustration de fond est © Microsoft Corporation et Epic Games. Xbox 360 est une marque de Microsoft${NB}; Nintendo Switch est ` +
      'une marque de Nintendo. gears-nx est un projet de fans non officiel, ni affilié, ni approuvé, ni sponsorisé par Epic ' +
      `Games, Microsoft ou Nintendo. Ce site n'héberge ni ne distribue de données du jeu ni de shaders${NB}: vos fichiers ` +
      'sont lus uniquement dans votre navigateur, ne sont jamais envoyés, et tout est créé sur votre ordinateur. Il vous ' +
      'faut votre propre copie du jeu, obtenue légalement.',
    pageHowto:
      '<h3>Avant de commencer</h3><ul><li>Extrayez votre disque Xbox 360 de Gears of War en <code>.iso</code>, ou dans un ' +
      'dossier (il doit contenir <code>default.xex</code> et <code>WarGame/</code>).</li><li>Récupérez la title update 5 ' +
      `sur la même console${NB}: le paquet <code>LIVE</code> (nommé comme <code>TU_...</code>) ou le dossier où elle a été ` +
      `extraite.</li><li>Utilisez Chrome, Edge ou Firefox à jour sur un ordinateur. La création du paquet prend du temps${NB}: ` +
      'les shaders sont compilés sur tous les cœurs de votre ordinateur.</li></ul>' +
      '<h3>Étape par étape</h3><ol><li>À l\'étape 1, choisissez le disque (image ou dossier). Sa ligne passe au vert quand ' +
      'il est pris en charge.</li><li>Choisissez la title update 5 sur la deuxième ligne.</li><li>À l\'étape 2, choisissez ' +
      '<strong>Créer gears-nx.zip</strong> la première fois, ou <strong>Créer gears-nx-update.zip</strong> pour mettre à ' +
      `jour un jeu déjà installé. Le zip se télécharge pendant sa création${NB}: gardez la page ouverte jusqu'à la fin.</li>` +
      '<li>Décompressez le zip à la racine de la carte SD et lancez le jeu avec le forwarder Gears Of War.</li></ol>',
    pageRequirements:
      '<h3>Ce qu\'il vous faut</h3><ul><li>Une Nintendo Switch capable de lancer des homebrews, avec un firmware ' +
      'personnalisé comme <strong>Atmosphère</strong>.</li><li>Votre propre <strong>disque Xbox 360 de Gears of War</strong> ' +
      'et sa <strong>title update 5</strong>, extraits de votre console.</li><li>De l\'espace libre sur la carte SD pour ' +
      'tout le jeu (plusieurs Go), et autant sur votre ordinateur pour le zip.</li><li>Un ordinateur avec un navigateur à ' +
      'jour.</li></ul><h3>Comment le lancer</h3><p>Avec le forwarder <strong>Gears Of War</strong> créé dans Sphaira avec ' +
      '<strong>Address Space</strong> sur <strong>39-bit</strong>, depuis le menu HOME.</p>',
    pageControls:
      `<p>La manette Switch fonctionne comme une manette Xbox 360, chaque bouton selon sa lettre${NB}: le A de la Switch est le A de la Xbox.</p>` +
      controls(['Xbox 360', 'Switch', 'Action'], { 'Left stick': 'Stick gauche', 'Right stick': 'Stick droit', 'D-pad': 'Croix directionnelle' },
        ['Se déplacer', 'Caméra', 'Viser', 'Tirer', 'Couverture, course, esquive', 'Corps à corps',
          'Recharger, utiliser, ramasser', 'Regarder le point d\'intérêt', 'Affichage tactique', 'Rechargement actif',
          'Choisir l\'arme', 'Pause', 'Objectifs']) +
      `<h3>Visée au gyroscope</h3><p>Vous pouvez aussi viser en bougeant la manette (gyroscope). Il est <strong>désactivé</strong> par défaut${NB}: activez-le dans les options de manette du jeu, sur la ligne <strong>GIROSCOPIO</strong>, ou dans <code>switch/gears-nx/gears.toml</code> avec <code>gears_gyro_aiming = "aim"</code> (tant que ZL est maintenu) ou <code>"always"</code> (tout le temps).</p>`,
    pageFaq:
      `<h3>Pourquoi ai-je besoin de ma propre copie${NB}?</h3><p>Cette page n'héberge ni n'envoie aucune partie du jeu${NB}: ` +
      'elle crée le paquet à partir de votre copie, dans votre navigateur.</p>' +
      `<h3>Quelle édition fonctionne${NB}?</h3><p>Seulement le <strong>disque Xbox 360</strong> avec la <strong>title update ` +
      '5</strong>. La page vérifie les deux et vous prévient si un fichier n\'est pas le bon.</p>' +
      `<h3>Quelque chose est-il envoyé${NB}?</h3><p>Non. Vos fichiers sont lus uniquement dans votre navigateur et le zip ` +
      'est enregistré directement sur votre ordinateur.</p>' +
      `<h3>Comment mettre à jour${NB}?</h3><p>Créez <code>gears-nx-update.zip</code> sur cette page et copiez ses deux fichiers dans <code>switch/gears-nx/</code> ` +
      `en remplaçant les anciens. Il contient le nouveau programme et son <code>gears.toml</code> (vos réglages reviennent par défaut)${NB}; les shaders et sauvegardes déjà sur la console restent.` + '</p>' +
      `<h3>Que sont les shaders${NB}?</h3><p>De petits programmes pour le GPU. Cette page les crée à partir des fichiers de ` +
      'votre jeu et les compile pour la Switch pendant la création du paquet, donc le premier lancement les charge seulement.</p>' +
      `<h3>Où sont les réglages${NB}?</h3><p>Le jeu écrit <code>switch/gears-nx/gears.toml</code> à son premier lancement.</p>` +
      '<h3>Pourquoi le jeu affiche-t-il « Disc Read Error » ?</h3><p>Le jeu n\'a pas pu lire l\'un de ses fichiers : il manque ou il est incomplet. Cela arrive quand le jeu est assemblé à la main (seulement le NRO des Releases avec des fichiers venus d\'ailleurs, ou sans le dossier <code>update/</code> de la title update 5), ou quand le zip n\'est pas décompressé ou copié en entier sur la carte SD. Voir <a href="#troubleshooting">Dépannage</a>.</p>' +
      `<h3>Vous voulez porter un jeu Xbox 360 sur Nintendo Switch${NB}?</h3><p>Utilisez ${link(PROMPT_PORT, 'ce prompt')}.</p><h3>Vous avez déjà un portage Xbox 360 vers Nintendo Switch et voulez améliorer ses performances${NB}?</h3><p>Utilisez ${link(PROMPT_REBASE, 'cet autre prompt')}.</p>`,
    pageTrouble:
      `<h3>La page n'accepte pas mon disque</h3><p>Il faut le disque Xbox 360 complet${NB}: un <code>.iso</code> ou le dossier ` +
      'extrait en entier. Les autres éditions et les copies incomplètes sont refusées, et la page indique ce qui manque.</p>' +
      `<h3>La page n'accepte pas ma mise à jour</h3><p>Ce doit être la title update 5 du même jeu${NB}: son paquet ` +
      '<code>LIVE</code>, ou le dossier avec <code>default.xexp</code>.</p><h3>Le téléchargement s\'arrête</h3><p>Gardez la ' +
      'page ouverte et l\'ordinateur allumé jusqu\'à la fin, et vérifiez qu\'il y a assez d\'espace libre pour le zip.</p>' +
      '<h3>Le jeu ne démarre pas</h3><p>Vérifiez que <code>switch/gears-nx/</code> est à la racine de la carte SD et que ' +
      `le forwarder utilise l'Address Space <strong>39-bit</strong>.</p><h3>« Disc Read Error » au chargement</h3><p>Un fichier du jeu manque ou est abîmé. Refaites <code>gears-nx.zip</code> sur cette page avec votre disque et la title update 5, et décompressez-le en entier à la racine de la carte SD en laissant remplacer les fichiers présents ; n'utilisez pas seulement le NRO des Releases. Si cela continue, ajoutez <code>log_level = "warning"</code> et <code>log_file_writer = true</code> à <code>switch/gears-nx/gears.toml</code>, refaites-le et envoyez les fichiers de <code>switch/gears-nx/logs/rex/</code> avec ${link(ISSUES, 'votre rapport')}.</p><p>Autre chose${NB}? Voir <a href="#report">Signaler un bug</a>.</p>`,
    pageReport:
      `<p>Vous avez trouvé un bug${NB}? Ouvrez un ticket sur ${link(ISSUES, 'GitHub')}. Indiquez${NB}:</p><ul><li>La version ` +
      'de gears-nx installée.</li><li>Si vous jouez sur le dock ou en mode portable.</li><li>Ce que vous faisiez juste ' +
      'avant le problème, et s\'il se reproduit.</li><li>Les fichiers de <code>switch/gears-nx/logs/</code>, s\'il y en a.</li>' +
      '<li>Une photo ou une vidéo, si c\'est quelque chose qui se voit ou s\'entend.</li></ul>',
    pageNews: `<h3>1.0.1</h3><ul><li>Coopération en écran partagé : appuyez sur <strong>Y sur la deuxième manette</strong> pour connecter le joueur 2. Jusque-là, n'importe quelle manette contrôle le joueur 1.</li><li>Visée au gyroscope : rotation gauche-droite corrigée avec la manette Pro, nouvelle option pour l'inverser, et en écran partagé chaque joueur vise avec sa propre manette.</li><li>Espagnol d'Amérique latine (option Région, sous Langue).</li><li>Corrections et optimisations de renut_nx_ultimate_base.</li></ul><h3>1.0.0</h3><ul><li>Première version${NB}: portage natif de <strong>Gears of War</strong> (Xbox 360, title update 5) sur Nintendo Switch.</li><li>Cette page crée le paquet complet dans votre navigateur, shaders compris.</li></ul>`,
    pageMedia: `<p>Des captures et des vidéos de gears-nx sur Switch arriveront bientôt. En attendant, vous trouverez des vidéos sur ${link(YOUTUBE, 'YouTube')}.</p>`,
    pageDisclaimer:
      `<ul><li><strong>gears-nx est un portage fait par la communauté.</strong> Il repose sur ${B} (ChanseyIsTheBest), le ` +
      `SDK ${RX} et le moteur de rendu ${DK}, adaptés à la Nintendo Switch.</li><li><strong>Ce portage est gratuit.</strong> ` +
      'Sa vente est interdite. Si vous avez payé pour l\'obtenir ou le faire installer, vous avez été arnaqué.</li>' +
      '<li><strong>Les paquets partagés avec le jeu déjà inclus ne viennent pas de ce projet</strong>, et partager le jeu ' +
      `ainsi est illégal. Cette page ne le fait jamais${NB}: vous devez fournir votre propre copie.</li><li><strong>Gears of ` +
      'War est une marque de Microsoft.</strong> Ce projet <strong>n\'est pas affilié à Epic Games, Microsoft ou ' +
      `Nintendo</strong>.</li></ul><p><strong>Sources officielles${NB}:</strong> uniquement cette page et le dépôt ` +
      `${link(REPO, 'gears-nx')} sur GitHub.</p>`,
    navPorts: 'Mes portages',
    pagePorts: myPorts(`Mes autres portages sur Nintendo Switch, chacun avec son installateur web${NB}:`, 'Dépôt GitHub', 'Installateur web'),
    spzIntro:
      `<strong>Switch Port Zone</strong> est un serveur Discord créé par ${link(CHANSEY, 'ChanseyIsTheBest')}, consacré aux ` +
      'portages sur Nintendo Switch. Vous y trouverez d\'autres portages, des guides pour en faire et des personnes qui en ' +
      'font, prêtes à aider.',
    spzRules: 'Règles du serveur',
    spzRule1: 'Anglais uniquement.',
    spzRule2: 'Pas de harcèlement ni de trolling.',
    spzRule3: '<strong>Pas de piratage.</strong>',
    spzRule4: `Utilisez chaque salon pour ce à quoi il sert${NB}: par exemple, demandez des portages dans #request-ports.`,
    spzRule5: 'Pas d\'autopromotion (votre chaîne YouTube, votre serveur Discord, Ko-fi, PayPal, etc.) sans autorisation.',
    spzRule6: 'Pas de spam.',
    spzRule7: 'Respectez tous les membres, ainsi que les administrateurs et les modérateurs.',
    spzRule8: 'Pas de comptes multiples.',
    spzPiracy:
      '<strong>Le piratage n\'est autorisé sous aucune forme.</strong> Ne partagez pas et ne demandez pas de liens pour ' +
      'télécharger des jeux. Utilisez uniquement les jeux extraits de vos propres disques.',
    spzPrompts:
      `<h3>Vous voulez porter un jeu Xbox 360 sur Nintendo Switch${NB}?</h3><p>Utilisez ${link(PROMPT_PORT, 'ce prompt')}.</p><h3>Vous avez déjà un portage Xbox 360 vers Nintendo Switch et voulez améliorer ses performances${NB}?</h3><p>Utilisez ${link(PROMPT_REBASE, 'cet autre prompt')}.</p>`,
    spzJoin: 'Rejoindre Switch Port Zone',
    crStevens: `<strong>StevensND</strong>${NB}: gears-nx, le portage sur Nintendo Switch, et cette page.`,
    crBase: `<strong>ChanseyIsTheBest</strong>${NB}: ${B}, la base de ce portage, et l'installateur web dont vient cette page.`,
    crRexglue: `${RX}${NB}: le SDK de recompilation Xbox 360 qu'utilise la base.`,
    crRenut: `<strong>masterspike52</strong>${NB}: ${RN}, le moteur de rendu dont cette page exécute la chaîne de shaders.`,
    crDevkit: `<strong>fincs</strong> et ${link('https://devkitpro.org', 'devkitPro')}${NB}: deko3d, uam, libnx et les outils pour créer des homebrews Switch.`,
    crLibs: `<strong>XenosRecomp</strong>, <strong>DirectXShaderCompiler</strong>, <strong>SPIRV-Cross</strong>, <strong>Pyodide</strong>, <strong>LZ4</strong> et <strong>libmspack</strong>${NB}: les outils qu'exécute cette page (voir NOTICES.md).`,
    crFont: `<strong>CGF Locust Resistance</strong> (Chris Garrett), police gratuite de dafont.com${NB}: la police du titre.`,
    crMicrosoft: `<strong>Epic Games</strong> et <strong>Microsoft</strong>${NB}: Gears of War. gears-nx est un projet de fans non officiel.`,
  },

  de: {
    forwarderShotAlt: 'Der Bildschirm Create Forwarder von Sphaira für Gears Of War, mit Address Space auf 39-bit.',
    menuTitle: 'Menü',
    menuOpen: 'Menü öffnen',
    menuClose: 'Menü schließen',
    menuInstaller: 'Installer',
    menuHelp: 'Hilfe',
    menuAbout: 'Über gears-nx',
    menuLinks: 'Links',
    menuDisclaimer: 'Hinweis',
    menuCredits: 'Credits',
    navHowto: 'So benutzt du den Installer',
    navRequirements: 'Voraussetzungen',
    navControls: 'Steuerung',
    navFaq: 'FAQ',
    navTrouble: 'Fehlerbehebung',
    navReport: 'Fehler melden',
    navNews: 'Änderungsprotokoll',
    navMedia: 'Bilder und Videos',
    helpButton: 'Hilfe',
    languageBar: 'Sprache',
    backToSteps: 'Zurück zum Installer',
    lead:
      'Erstellt das <strong>Nintendo Switch</strong>-Paket von <strong>Gears of War</strong> aus deiner eigenen ' +
      '<strong>Xbox 360</strong>-Kopie. <span class="line">Alles läuft in <strong>diesem Browser</strong>: Nichts wird hochgeladen.</span><br>' +
      `Der Port basiert auf ${B} von <strong>ChanseyIsTheBest</strong>, mit dem ${RX}-SDK und dem ${DK}-Renderer.`,
    step1: '1. Wähle die Spieldateien',
    gameName: 'Gears of War · Xbox-360-Disc',
    updateName: 'Title Update 5',
    chooseIso: 'Disc-Image (.iso)',
    chooseFolder: 'Entpackter Ordner',
    choosePackage: 'Update-Paket',
    gameNotChosen: 'Noch nicht gewählt. Die Disc als <code>.iso</code> oder der Ordner, in den sie entpackt wurde (mit <code>default.xex</code> und <code>WarGame/</code>).',
    updateNotChosen: 'Noch nicht gewählt. Das <code>LIVE</code>-Paket von Title Update 5, der Ordner, der es enthält, oder der Ordner, in den es entpackt wurde (mit <code>default.xexp</code>).',
    ownCopy:
      '<span class="own"><strong>Wichtig:</strong> Du brauchst deine eigene Kopie, von deiner Konsole gesichert: die <strong>Xbox-360-Disc</strong> ' +
      'von Gears of War <strong>und ihr Title Update 5</strong>.</span><span class="shas"><span class="sha">SHA-256 der richtigen <code>.iso</code>: ' + ISO_SHA + '</span>' +
      '<span class="sha">' + 'SHA-256 der richtigen <code>default.xex</code>: ' + XEX_SHA + '</span>' +
      '<span class="sha">' + 'SHA-256 der richtigen <code>default.xexp</code>: ' + XEXP_SHA + '</span></span>',
    step2: '2. Erstelle das Paket',
    step2First: 'Wenn du das Spiel zum ersten Mal installierst, nimm:',
    create: 'gears-nx.zip erstellen',
    step2Update: 'Wenn das Spiel schon installiert ist und du es nur aktualisieren willst (das Spielprogramm und seine gears.toml; Shader und Spielstände bleiben), nimm:',
    createUpdate: 'gears-nx-update.zip erstellen',
    step2Needs: 'Beide brauchen Disc und Title Update aus Schritt 1: das volle Paket macht daraus die Shader, das Update prüft sie nur.',
    step3: '3. Kopiere es auf die Switch',
    step3Extract:
      'Entpacke die <code>.zip</code> ins <strong>Hauptverzeichnis der SD-Karte</strong>: Sie erstellt ' +
      '<code>switch/gears-nx/</code>. Update: seine zwei Dateien dorthin kopieren.',
    step3Start:
      'Starte das Spiel mit dem Forwarder <strong>Gears Of War</strong> im HOME-Menü. Wenn du ihn noch nicht hast, erstelle ' +
      `ihn in ${SPHAIRA}: Such das Spiel, drück X, wähle <strong>Install Forwarder</strong>, stell <strong>Address ` +
      'Space</strong> auf <strong>39-bit</strong> und wähle <strong>Create Forwarder</strong>.',
    step3Shaders: 'Die Shader sind schon im Paket: Der erste Start lädt sie nur, er kompiliert sie nicht.',
    filesChosen: '{what}: {count} Dateien, {size}',
    checkingXex: 'default.xex wird geprüft...',
    noXex: 'Keine default.xex: Wähle den Ordner, in den die Disc entpackt wurde, oder das Disc-Image.',
    unsupportedXex: 'Diese default.xex wird von dieser Version nicht unterstützt. Ihr SHA-256: {hash}',
    missingFiles: 'Es fehlen Dateien ({list}): Wähle das vollständige entpackte Spiel.',
    gameSupported: 'Gears of War ({edition}), unterstützt.',
    notIso: '{name} ist kein Xbox-360-Disc-Image.',
    checkingUpdate: 'Das Update wird geprüft...',
    noUpdateRelease: 'Diese Version nimmt kein Title Update.',
    updateSupported: 'Title Update 5, unterstützt.',
    shaXex: 'SHA-256 von default.xex',
    shaIso: 'SHA-256 der .iso',
    shaXexp: 'SHA-256 von default.xexp',
    shaWorking: 'wird berechnet… {percent} %',
    shaRight: '✓ richtig',
    shaOther: 'nicht der Referenzwert (anderer Dump: geht trotzdem, default.xex ist kompatibel)',
    shaMake: 'berechnen',
    notPackage: '{name} ist kein Xbox-360-Paket: Wähle die Datei des Updates (ein LIVE-Paket, benannt wie TU_...).',
    noXexp: 'Keine default.xexp und kein Update-Paket in diesem Ordner.',
    noStreaming: 'Dieser Browser kann keinen Download streamen (keine Service Worker). Nimm ein aktuelles Chrome, Edge oder Firefox.',
    preparing: 'Vorbereitung...',
    working: '{name} wird erstellt...',
    downloadStarted: 'Download gestartet: {name}, etwa {size}. Lass diese Seite offen, bis er fertig ist.',
    ready: '{name} ist fertig.',
    finished: 'Fertig in {seconds} s: {name} ist {size} groß.',
    failed: 'Es hat nicht geklappt.',
    error: 'Fehler: {message}',
    sourceCode: 'Quellcode',
    signature: 'ein Projekt von StevensND',
    legal:
      'Gears of War ist eine Marke der Microsoft Corporation. Das Hintergrundbild ist © Microsoft Corporation und Epic Games. Xbox 360 ist eine Marke von Microsoft; Nintendo Switch ist ' +
      'eine Marke von Nintendo. gears-nx ist ein inoffizielles Fanprojekt ohne Verbindung zu Epic Games, ' +
      'Microsoft oder Nintendo, von ihnen weder unterstützt noch gesponsert. Diese Seite verbreitet keine Spieldaten ' +
      'und keine Shader: Deine Dateien werden nur in deinem Browser gelesen, nie hochgeladen, und alles entsteht auf ' +
      'deinem Computer. Du brauchst deine eigene, legal erworbene Kopie des Spiels.',
    pageHowto:
      '<h3>Bevor du anfängst</h3><ul><li>Sichere deine Xbox-360-Disc von Gears of War als <code>.iso</code> oder entpacke ' +
      'sie in einen Ordner (er muss <code>default.xex</code> und <code>WarGame/</code> enthalten).</li><li>Hol dir Title ' +
      'Update 5 von derselben Konsole: das <code>LIVE</code>-Paket (benannt wie <code>TU_...</code>) oder den Ordner, in ' +
      'den es entpackt wurde.</li><li>Nimm ein aktuelles Chrome, Edge oder Firefox auf einem Computer. Das Paket zu ' +
      'erstellen dauert eine Weile: Die Shader werden auf allen Kernen deines Computers kompiliert.</li></ul>' +
      '<h3>Schritt für Schritt</h3><ol><li>Wähle in Schritt 1 die Disc (Image oder Ordner). Ihre Zeile wird grün, wenn ' +
      'sie unterstützt wird.</li><li>Wähle Title Update 5 in der zweiten Zeile.</li><li>Wähle in Schritt 2 beim ersten ' +
      'Mal <strong>gears-nx.zip erstellen</strong> oder <strong>gears-nx-update.zip erstellen</strong>, um ein schon ' +
      'installiertes Spiel zu aktualisieren. Die Zip wird beim Erstellen heruntergeladen: Lass die Seite offen, bis sie ' +
      'fertig ist.</li><li>Entpacke die Zip ins Hauptverzeichnis der SD-Karte und starte das Spiel mit dem Forwarder ' +
      'Gears Of War.</li></ol>',
    pageRequirements:
      '<h3>Was du brauchst</h3><ul><li>Eine Nintendo Switch, die Homebrew ausführen kann, mit einer Custom Firmware wie ' +
      '<strong>Atmosphère</strong>.</li><li>Deine eigene <strong>Xbox-360-Disc von Gears of War</strong> und ihr ' +
      '<strong>Title Update 5</strong>, von deiner Konsole gesichert.</li><li>Freien Platz auf der SD-Karte für das ganze ' +
      'Spiel (mehrere GB) und genauso viel auf deinem Computer für die Zip.</li><li>Einen Computer mit einem aktuellen ' +
      'Browser.</li></ul><h3>So startest du es</h3><p>Mit dem Forwarder <strong>Gears Of War</strong>, in Sphaira mit ' +
      '<strong>Address Space</strong> auf <strong>39-bit</strong> erstellt, im HOME-Menü.</p>',
    pageControls:
      '<p>Der Switch-Controller funktioniert wie ein Xbox-360-Controller, jede Taste nach ihrem Buchstaben: A auf der Switch ist A auf der Xbox.</p>' +
      controls(['Xbox 360', 'Switch', 'Aktion'], { 'Left stick': 'Linker Stick', 'Right stick': 'Rechter Stick', 'D-pad': 'Steuerkreuz' },
        ['Bewegen', 'Kamera', 'Zielen', 'Schießen', 'Deckung, Sprint, Ausweichen', 'Nahkampf',
          'Nachladen, benutzen, aufheben', 'Zum Interessenpunkt schauen', 'Taktische Anzeige', 'Aktives Nachladen',
          'Waffe wählen', 'Pause', 'Ziele']) +
      `<h3>Gyro-Zielen</h3><p>Du kannst auch zielen, indem du den Controller bewegst (Gyro). Es ist standardmäßig <strong>aus</strong>: Schalte es in den Controller-Optionen des Spiels in der Zeile <strong>GIROSCOPIO</strong> ein, oder in <code>switch/gears-nx/gears.toml</code> mit <code>gears_gyro_aiming = "aim"</code> (solange ZL gedrückt ist) oder <code>"always"</code> (immer).</p>`,
    pageFaq:
      '<h3>Warum brauche ich meine eigene Kopie?</h3><p>Diese Seite hostet oder sendet keinen Teil des Spiels: Sie ' +
      'erstellt das Paket aus deiner Kopie, in deinem Browser.</p><h3>Welche Edition funktioniert?</h3><p>Nur die ' +
      '<strong>Xbox-360-Disc</strong> mit <strong>Title Update 5</strong>. Die Seite prüft beides und sagt dir, wenn eine ' +
      'Datei nicht die richtige ist.</p><h3>Wird etwas hochgeladen?</h3><p>Nein. Deine Dateien werden nur in deinem ' +
      'Browser gelesen und die Zip wird direkt auf deinem Computer gespeichert.</p><h3>Wie aktualisiere ich?</h3><p>Erstelle ' +
      '<code>gears-nx-update.zip</code> auf dieser Seite und kopiere ihre zwei Dateien nach <code>switch/gears-nx/</code> und ersetze die alten. Sie enthält das neue Programm und seine <code>gears.toml</code> (deine Einstellungen werden zurückgesetzt); Shader und Spielstände auf der Konsole bleiben, wie sie sind.</p>' +
      '<h3>Was sind die Shader?</h3><p>Kleine Programme für die GPU. Diese Seite erstellt sie aus deinen Spieldateien und ' +
      'kompiliert sie für die Switch, während sie das Paket macht, also lädt der erste Start sie nur.</p>' +
      '<h3>Wo sind die Einstellungen?</h3><p>Das Spiel schreibt <code>switch/gears-nx/gears.toml</code> beim ersten Start.</p>' +
      '<h3>Warum zeigt das Spiel „Disc Read Error“?</h3><p>Das Spiel konnte eine seiner Dateien nicht lesen: Sie fehlt oder ist unvollständig. Das passiert, wenn das Spiel von Hand zusammengestellt wurde (nur die NRO aus den Releases mit Dateien von anderswo, oder ohne den Ordner <code>update/</code> von Title Update 5), oder wenn die Zip nicht vollständig entpackt oder auf die SD-Karte kopiert wurde. Siehe <a href="#troubleshooting">Problemlösung</a>.</p>' +
      `<h3>Du willst einen Port von Xbox 360 auf Nintendo Switch machen?</h3><p>Nutze ${link(PROMPT_PORT, 'diesen Prompt')}.</p><h3>Du hast schon einen fertigen Port von Xbox 360 auf Nintendo Switch und willst seine Leistung verbessern?</h3><p>Nutze ${link(PROMPT_REBASE, 'diesen anderen Prompt')}.</p>`,
    pageTrouble:
      '<h3>Die Seite nimmt meine Disc nicht an</h3><p>Sie braucht die vollständige Xbox-360-Disc: eine <code>.iso</code> ' +
      'oder den ganzen entpackten Ordner. Andere Editionen und unvollständige Kopien werden abgelehnt, und die Seite nennt, ' +
      'was fehlt.</p><h3>Die Seite nimmt mein Update nicht an</h3><p>Es muss Title Update 5 desselben Spiels sein: sein ' +
      '<code>LIVE</code>-Paket oder der Ordner mit <code>default.xexp</code>.</p><h3>Der Download bricht ab</h3><p>Lass ' +
      'die Seite offen und den Computer an, bis er fertig ist, und prüfe, ob genug Platz für die Zip frei ist.</p>' +
      '<h3>Das Spiel startet nicht</h3><p>Prüfe, ob <code>switch/gears-nx/</code> im Hauptverzeichnis der SD-Karte liegt ' +
      'und der Forwarder <strong>39-bit</strong> Address Space nutzt.</p><h3>„Disc Read Error“ beim Laden</h3><p>Eine Datei des Spiels fehlt oder ist beschädigt. Erstelle <code>gears-nx.zip</code> auf dieser Seite neu, mit deiner Disc und Title Update 5, und entpacke sie vollständig ins Hauptverzeichnis der SD-Karte, sodass sie die vorhandenen Dateien ersetzt; nimm nicht nur die NRO aus den Releases. Passiert es weiter, füge <code>log_level = "warning"</code> und <code>log_file_writer = true</code> zu <code>switch/gears-nx/gears.toml</code> hinzu, wiederhole es und schicke die Dateien aus <code>switch/gears-nx/logs/rex/</code> mit ' + link(ISSUES, 'deinem Bericht') + '.</p><p>Etwas anderes? Siehe <a href="#report">Fehler melden</a>.</p>',
    pageReport:
      `<p>Einen Fehler gefunden? Öffne ein Issue auf ${link(ISSUES, 'GitHub')}. Gib bitte an:</p><ul><li>Die installierte ` +
      'Version von gears-nx.</li><li>Ob du im Dock oder im Handheld-Modus spielst.</li><li>Was du kurz vor dem Problem ' +
      'gemacht hast und ob es wieder passiert.</li><li>Die Dateien in <code>switch/gears-nx/logs/</code>, falls vorhanden.</li>' +
      '<li>Ein Foto oder ein Video, wenn man es sehen oder hören kann.</li></ul>',
    pageNews: '<h3>1.0.1</h3><ul><li>Splitscreen-Koop: Drücke <strong>Y auf dem zweiten Controller</strong>, um Spieler 2 anzumelden. Bis dahin steuert jeder Controller Spieler 1.</li><li>Gyro-Zielen: Links-Rechts-Drehung mit dem Pro Controller korrigiert, neue Option zum Umkehren, und im Splitscreen zielt jeder Spieler mit seinem eigenen Controller.</li><li>Lateinamerikanisches Spanisch (Option Region, unter Sprache).</li><li>Korrekturen und Beschleunigungen aus renut_nx_ultimate_base.</li></ul><h3>1.0.0</h3><ul><li>Erste Version: nativer Port von <strong>Gears of War</strong> (Xbox 360, Title Update 5) für die Nintendo Switch.</li><li>Diese Seite erstellt das ganze Paket in deinem Browser, Shader inklusive.</li></ul>',
    pageMedia: `<p>Bilder und Videos von gears-nx auf der Switch kommen bald. Bis dahin findest du Videos auf ${link(YOUTUBE, 'YouTube')}.</p>`,
    pageDisclaimer:
      `<ul><li><strong>gears-nx ist ein Port aus der Community.</strong> Er basiert auf ${B} (ChanseyIsTheBest), dem ` +
      `${RX}-SDK und dem ${DK}-Renderer, angepasst an die Nintendo Switch.</li><li><strong>Dieser Port ist kostenlos.</strong> ` +
      'Ihn zu verkaufen ist nicht erlaubt. Wenn du dafür oder für die Installation bezahlt hast, wurdest du betrogen.</li>' +
      '<li><strong>Pakete, die mit dem Spiel darin geteilt werden, stammen nicht von diesem Projekt</strong>, und das ' +
      'Spiel so zu teilen ist illegal. Diese Seite tut das nie: Du musst deine eigene Kopie mitbringen.</li><li><strong>Gears ' +
      'of War ist eine Marke von Microsoft.</strong> Dieses Projekt <strong>steht in keiner Verbindung zu Epic Games, ' +
      'Microsoft oder Nintendo</strong>.</li></ul><p><strong>Offizielle Quellen:</strong> nur diese Seite und das ' +
      `Repository ${link(REPO, 'gears-nx')} auf GitHub.</p>`,
    navPorts: 'Meine Ports',
    pagePorts: myPorts(`Meine anderen Ports für Nintendo Switch, jeder mit seinem Web-Installer:`, 'GitHub-Repository', 'Web-Installer'),
    spzIntro:
      `<strong>Switch Port Zone</strong> ist ein Discord-Server von ${link(CHANSEY, 'ChanseyIsTheBest')} rund um Ports für ` +
      'die Nintendo Switch. Dort findest du weitere Ports, Anleitungen zum Portieren und Leute, die Ports machen und gern helfen.',
    spzRules: 'Serverregeln',
    spzRule1: 'Nur Englisch.',
    spzRule2: 'Kein Mobbing und kein Trolling.',
    spzRule3: '<strong>Keine Piraterie.</strong>',
    spzRule4: 'Nutze jeden Kanal für seinen Zweck: Wünsche dir zum Beispiel Ports in #request-ports.',
    spzRule5: 'Keine Eigenwerbung (dein YouTube-Kanal, dein Discord-Server, Ko-fi, PayPal usw.) ohne Erlaubnis.',
    spzRule6: 'Kein Spam.',
    spzRule7: 'Respektiere alle Mitglieder sowie die Admins und Moderatoren.',
    spzRule8: 'Keine Zweitaccounts.',
    spzPiracy:
      '<strong>Piraterie ist in keiner Form erlaubt.</strong> Teile keine Links zum Herunterladen von Spielen und frage ' +
      'nicht danach. Nutze nur Spiele, die du von deinen eigenen Discs gesichert hast.',
    spzPrompts:
      `<h3>Du willst einen Port von Xbox 360 auf Nintendo Switch machen?</h3><p>Nutze ${link(PROMPT_PORT, 'diesen Prompt')}.</p><h3>Du hast schon einen fertigen Port von Xbox 360 auf Nintendo Switch und willst seine Leistung verbessern?</h3><p>Nutze ${link(PROMPT_REBASE, 'diesen anderen Prompt')}.</p>`,
    spzJoin: 'Switch Port Zone beitreten',
    crStevens: '<strong>StevensND</strong>: gears-nx, der Port für die Nintendo Switch, und diese Seite.',
    crBase: `<strong>ChanseyIsTheBest</strong>: ${B}, die Basis dieses Ports, und der Web-Installer, aus dem diese Seite stammt.`,
    crRexglue: `${RX}: das Xbox-360-Rekompilierungs-SDK, das die Basis nutzt.`,
    crRenut: `<strong>masterspike52</strong>: ${RN}, der Renderer, dessen Shader-Kette diese Seite ausführt.`,
    crDevkit: `<strong>fincs</strong> und ${link('https://devkitpro.org', 'devkitPro')}: deko3d, uam, libnx und die Werkzeuge für Switch-Homebrew.`,
    crLibs: '<strong>XenosRecomp</strong>, <strong>DirectXShaderCompiler</strong>, <strong>SPIRV-Cross</strong>, <strong>Pyodide</strong>, <strong>LZ4</strong> und <strong>libmspack</strong>: die Werkzeuge, die diese Seite ausführt (siehe NOTICES.md).',
    crFont: '<strong>CGF Locust Resistance</strong> (Chris Garrett), kostenlose Schrift von dafont.com: die Schrift des Titels.',
    crMicrosoft: '<strong>Epic Games</strong> und <strong>Microsoft</strong>: Gears of War. gears-nx ist ein inoffizielles Fanprojekt.',
  },

  it: {
    forwarderShotAlt: "La schermata Create Forwarder di Sphaira per Gears Of War, con l'Address Space su 39-bit.",
    menuTitle: 'Menu',
    menuOpen: 'Apri il menu',
    menuClose: 'Chiudi il menu',
    menuInstaller: 'Installer',
    menuHelp: 'Aiuto',
    menuAbout: 'Info su gears-nx',
    menuLinks: 'Link',
    menuDisclaimer: 'Avvertenza',
    menuCredits: 'Crediti',
    navHowto: 'Come usare l\'installer',
    navRequirements: 'Requisiti',
    navControls: 'Comandi',
    navFaq: 'Domande frequenti',
    navTrouble: 'Risoluzione dei problemi',
    navReport: 'Segnala un bug',
    navNews: 'Registro delle modifiche',
    navMedia: 'Immagini e video',
    helpButton: 'Aiuto',
    languageBar: 'Lingua',
    backToSteps: 'Torna all\'installer',
    lead:
      'Crea il pacchetto <strong>Nintendo Switch</strong> di <strong>Gears of War</strong> dalla tua copia per ' +
      '<strong>Xbox 360</strong>. <span class="line">Tutto avviene in <strong>questo browser</strong>: non viene caricato nulla.</span><br>' +
      `Il port si basa su ${B} di <strong>ChanseyIsTheBest</strong>, con l'SDK ${RX} e il renderer ${DK}.`,
    step1: '1. Scegli i file del gioco',
    gameName: 'Gears of War · disco Xbox 360',
    updateName: 'Title update 5',
    chooseIso: 'Immagine disco (.iso)',
    chooseFolder: 'Cartella estratta',
    choosePackage: 'Pacchetto dell\'aggiornamento',
    gameNotChosen: 'Non ancora scelto. Il disco come <code>.iso</code>, o la cartella in cui è stato estratto (con <code>default.xex</code> e <code>WarGame/</code>).',
    updateNotChosen: 'Non ancora scelto. Il pacchetto <code>LIVE</code> della title update 5, la cartella che lo contiene, o la cartella in cui è stata estratta (con <code>default.xexp</code>).',
    ownCopy:
      '<span class="own"><strong>Importante:</strong> ti serve la tua copia, estratta dalla tua console: il <strong>disco Xbox 360</strong> ' +
      'di Gears of War <strong>e la sua title update 5</strong>.</span><span class="shas"><span class="sha">SHA-256 dell\'<code>.iso</code> giusta: ' + ISO_SHA + '</span>' +
      '<span class="sha">' + 'SHA-256 del <code>default.xex</code> giusto: ' + XEX_SHA + '</span>' +
      '<span class="sha">' + 'SHA-256 del <code>default.xexp</code> giusto: ' + XEXP_SHA + '</span></span>',
    step2: '2. Crea il pacchetto',
    step2First: 'Se installi il gioco per la prima volta, usa:',
    create: 'Crea gears-nx.zip',
    step2Update: 'Se il gioco è già installato e vuoi solo aggiornarlo (il programma del gioco e il suo gears.toml; shader e salvataggi restano come sono), usa:',
    createUpdate: 'Crea gears-nx-update.zip',
    step2Needs: 'Entrambi richiedono il disco e il title update scelti al passo 1. Il pacchetto completo crea gli shader da questi; l\'aggiornamento li controlla soltanto e richiede pochi secondi.',
    step3: '3. Copialo sulla Switch',
    step3Extract:
      'Estrai lo <code>.zip</code> scaricato nella <strong>radice della scheda SD</strong>: crea ' +
      '<code>switch/gears-nx/</code>. Per aggiornare, copia in quella cartella i due file dello zip di aggiornamento.',
    step3Start:
      'Avvia il gioco con il forwarder <strong>Gears Of War</strong> dal menu HOME. Se non lo hai ancora, crealo in ' +
      `${SPHAIRA}: trova il gioco, premi X, scegli <strong>Install Forwarder</strong>, imposta <strong>Address ` +
      'Space</strong> su <strong>39-bit</strong> e scegli <strong>Create Forwarder</strong>.',
    step3Shaders: 'Gli shader sono già nel pacchetto: il primo avvio li carica soltanto, non li compila.',
    filesChosen: '{what}: {count} file, {size}',
    checkingXex: 'Controllo di default.xex...',
    noXex: 'Nessun default.xex: scegli la cartella in cui è stato estratto il disco, o l\'immagine disco.',
    unsupportedXex: 'Questo default.xex non è supportato da questa versione. Il suo SHA-256: {hash}',
    missingFiles: 'Mancano dei file ({list}): scegli il gioco estratto completo.',
    gameSupported: 'Gears of War ({edition}), supportato.',
    notIso: '{name} non è un\'immagine disco Xbox 360.',
    checkingUpdate: 'Controllo dell\'aggiornamento...',
    noUpdateRelease: 'Questa versione non usa alcuna title update.',
    updateSupported: 'Title update 5, supportata.',
    shaXex: 'SHA-256 di default.xex',
    shaIso: 'SHA-256 della .iso',
    shaXexp: 'SHA-256 di default.xexp',
    shaWorking: 'calcolo… {percent} %',
    shaRight: '✓ corretto',
    shaOther: 'diverso da quello di riferimento (altro dump: funziona comunque, default.xex è compatibile)',
    shaMake: 'calcola',
    notPackage: '{name} non è un pacchetto Xbox 360: scegli il file dell\'aggiornamento (un pacchetto LIVE, con un nome come TU_...).',
    noXexp: 'Nessun default.xexp e nessun pacchetto di aggiornamento in questa cartella.',
    noStreaming: 'Questo browser non può scaricare in streaming (niente service worker). Usa Chrome, Edge o Firefox aggiornati.',
    preparing: 'Preparazione...',
    working: 'Creazione di {name}...',
    downloadStarted: 'Download avviato: {name}, circa {size}. Tieni aperta questa pagina finché non finisce.',
    ready: '{name} è pronto.',
    finished: 'Finito in {seconds} s: {name} pesa {size}.',
    failed: 'Non ha funzionato.',
    error: 'Errore: {message}',
    sourceCode: 'Codice sorgente',
    signature: 'un progetto di StevensND',
    legal:
      'Gears of War è un marchio di Microsoft Corporation. L\'immagine di sfondo è © Microsoft Corporation ed Epic Games. Xbox 360 è un marchio di Microsoft; Nintendo Switch è un ' +
      'marchio di Nintendo. gears-nx è un progetto amatoriale non ufficiale, non affiliato, approvato o sponsorizzato da ' +
      'Epic Games, Microsoft o Nintendo. Questo sito non ospita né distribuisce dati del gioco o shader: i tuoi file ' +
      'vengono letti solo nel tuo browser, non vengono mai caricati, e tutto viene creato sul tuo computer. Ti serve la ' +
      'tua copia del gioco, ottenuta legalmente.',
    pageHowto:
      '<h3>Prima di iniziare</h3><ul><li>Estrai il tuo disco Xbox 360 di Gears of War come <code>.iso</code>, o in una ' +
      'cartella (deve contenere <code>default.xex</code> e <code>WarGame/</code>).</li><li>Prendi la title update 5 dalla ' +
      'stessa console: il pacchetto <code>LIVE</code> (con un nome come <code>TU_...</code>) o la cartella in cui è stata ' +
      'estratta.</li><li>Usa Chrome, Edge o Firefox aggiornati su un computer. Creare il pacchetto richiede un po\' di ' +
      'tempo: gli shader vengono compilati su tutti i core del computer.</li></ul>' +
      '<h3>Passo per passo</h3><ol><li>Al passo 1, scegli il disco (immagine o cartella). La sua riga diventa verde quando ' +
      'è supportato.</li><li>Scegli la title update 5 nella seconda riga.</li><li>Al passo 2, scegli <strong>Crea ' +
      'gears-nx.zip</strong> la prima volta, o <strong>Crea gears-nx-update.zip</strong> per aggiornare un gioco già ' +
      'installato. Lo zip si scarica mentre viene creato: tieni aperta la pagina finché non finisce.</li><li>Estrai lo zip ' +
      'nella radice della scheda SD e avvia il gioco con il forwarder Gears Of War.</li></ol>',
    pageRequirements:
      '<h3>Cosa ti serve</h3><ul><li>Una Nintendo Switch in grado di eseguire homebrew, con un custom firmware come ' +
      '<strong>Atmosphère</strong>.</li><li>Il tuo <strong>disco Xbox 360 di Gears of War</strong> e la sua <strong>title ' +
      'update 5</strong>, estratti dalla tua console.</li><li>Spazio libero sulla scheda SD per tutto il gioco (diversi GB), ' +
      'e altrettanto sul computer per lo zip.</li><li>Un computer con un browser aggiornato.</li></ul>' +
      '<h3>Come avviarlo</h3><p>Con il forwarder <strong>Gears Of War</strong> creato in Sphaira con <strong>Address ' +
      'Space</strong> su <strong>39-bit</strong>, dal menu HOME.</p>',
    pageControls:
      '<p>Il controller della Switch funziona come un controller Xbox 360, con ogni tasto secondo la sua lettera: la A della Switch è la A della Xbox.</p>' +
      controls(['Xbox 360', 'Switch', 'Azione'], { 'Left stick': 'Stick sinistro', 'Right stick': 'Stick destro', 'D-pad': 'Croce direzionale' },
        ['Muoversi', 'Telecamera', 'Mirare', 'Sparare', 'Copertura, corsa, schivata', 'Corpo a corpo',
          'Ricaricare, usare, raccogliere', 'Guardare il punto d\'interesse', 'Schermata tattica', 'Ricarica attiva',
          'Scegliere l\'arma', 'Pausa', 'Obiettivi']) +
      `<h3>Mira con il giroscopio</h3><p>Puoi anche mirare muovendo il controller (giroscopio). È <strong>disattivato</strong> per impostazione predefinita: attivalo nelle opzioni del controller del gioco, nella riga <strong>GIROSCOPIO</strong>, oppure in <code>switch/gears-nx/gears.toml</code> con <code>gears_gyro_aiming = "aim"</code> (mentre tieni premuto ZL) o <code>"always"</code> (sempre).</p>`,
    pageFaq:
      '<h3>Perché mi serve la mia copia?</h3><p>Questa pagina non ospita né invia alcuna parte del gioco: crea il pacchetto ' +
      'dalla tua copia, nel tuo browser.</p><h3>Quale edizione funziona?</h3><p>Solo il <strong>disco Xbox 360</strong> con ' +
      'la <strong>title update 5</strong>. La pagina li controlla entrambi e ti avvisa se un file non è quello giusto.</p>' +
      '<h3>Viene caricato qualcosa?</h3><p>No. I tuoi file vengono letti solo nel browser e lo zip viene salvato ' +
      'direttamente sul computer.</p><h3>Come aggiorno?</h3><p>Crea <code>gears-nx-update.zip</code> in questa pagina e ' +
      'copia i suoi due file in <code>switch/gears-nx/</code>, sostituendo quelli vecchi. Contiene il nuovo programma e il suo <code>gears.toml</code> (le impostazioni tornano a quelle predefinite); shader e salvataggi già sulla console restano come sono.</p><h3>Cosa sono gli shader?</h3><p>Piccoli programmi per la GPU. ' +
      'Questa pagina li crea dai file del tuo gioco e li compila per la Switch mentre crea il pacchetto, quindi il primo ' +
      'avvio li carica soltanto.</p><h3>Dove sono le impostazioni?</h3><p>Il gioco scrive ' +
      '<code>switch/gears-nx/gears.toml</code> al primo avvio.</p>' +
      '<h3>Perché il gioco mostra "Disc Read Error"?</h3><p>Il gioco non è riuscito a leggere uno dei suoi file: manca o è incompleto. Succede quando il gioco è stato messo insieme a mano (solo l\'NRO delle Releases con file presi altrove, o senza la cartella <code>update/</code> della title update 5), o quando lo zip non è stato estratto o copiato per intero sulla scheda SD. Vedi <a href="#troubleshooting">Risoluzione dei problemi</a>.</p>' +
      `<h3>Vuoi fare un port da Xbox 360 a Nintendo Switch?</h3><p>Usa ${link(PROMPT_PORT, 'questo prompt')}.</p><h3>Hai già un port da Xbox 360 a Nintendo Switch e vuoi migliorarne le prestazioni?</h3><p>Usa ${link(PROMPT_REBASE, "quest'altro prompt")}.</p>`,
    pageTrouble:
      '<h3>La pagina non accetta il mio disco</h3><p>Serve il disco Xbox 360 completo: un <code>.iso</code> o l\'intera ' +
      'cartella estratta. Altre edizioni e copie incomplete vengono rifiutate, e la pagina indica cosa manca.</p>' +
      '<h3>La pagina non accetta il mio aggiornamento</h3><p>Deve essere la title update 5 dello stesso gioco: il suo ' +
      'pacchetto <code>LIVE</code>, o la cartella con <code>default.xexp</code>.</p><h3>Il download si interrompe</h3>' +
      '<p>Tieni aperta la pagina e acceso il computer finché non finisce, e controlla che ci sia spazio libero per lo zip.</p>' +
      '<h3>Il gioco non si avvia</h3><p>Controlla che <code>switch/gears-nx/</code> sia nella radice della scheda SD e che ' +
      'il forwarder usi l\'Address Space <strong>39-bit</strong>.</p><h3>"Disc Read Error" durante il caricamento</h3><p>Un file del gioco manca o è danneggiato. Crea di nuovo <code>gears-nx.zip</code> in questa pagina con il tuo disco e la title update 5, ed estrailo per intero nella radice della scheda SD lasciando che sostituisca i file presenti; non usare solo l\'NRO delle Releases. Se continua, aggiungi <code>log_level = "warning"</code> e <code>log_file_writer = true</code> a <code>switch/gears-nx/gears.toml</code>, ripetilo e invia i file di <code>switch/gears-nx/logs/rex/</code> con ' + link(ISSUES, 'la tua segnalazione') + '.</p><p>Altro? Vedi <a href="#report">Segnala un bug</a>.</p>',
    pageReport:
      `<p>Hai trovato un bug? Apri una segnalazione su ${link(ISSUES, 'GitHub')}. Indica:</p><ul><li>La versione di ` +
      'gears-nx installata.</li><li>Se giochi sul dock o in modalità portatile.</li><li>Cosa stavi facendo poco prima del ' +
      'problema, e se si ripete.</li><li>I file in <code>switch/gears-nx/logs/</code>, se ci sono.</li><li>Una foto o un ' +
      'video, se è qualcosa che si vede o si sente.</li></ul>',
    pageNews: '<h3>1.0.1</h3><ul><li>Cooperativa a schermo condiviso: premi <strong>Y sul secondo controller</strong> per collegare il giocatore 2. Fino ad allora qualsiasi controller comanda il giocatore 1.</li><li>Mira giroscopica: corretta la rotazione sinistra-destra con il controller Pro, nuova opzione per invertirla e, a schermo condiviso, ogni giocatore mira con il proprio controller.</li><li>Spagnolo latinoamericano (opzione Regione, sotto Lingua).</li><li>Correzioni e ottimizzazioni da renut_nx_ultimate_base.</li></ul><h3>1.0.0</h3><ul><li>Prima versione: port nativo di <strong>Gears of War</strong> (Xbox 360, title update 5) per Nintendo Switch.</li><li>Questa pagina crea l\'intero pacchetto nel browser, shader inclusi.</li></ul>',
    pageMedia: `<p>Presto qui ci saranno immagini e video di gears-nx sulla Switch. Nel frattempo, trovi dei video su ${link(YOUTUBE, 'YouTube')}.</p>`,
    pageDisclaimer:
      `<ul><li><strong>gears-nx è un port creato dalla comunità.</strong> Si basa su ${B} (ChanseyIsTheBest), sull'SDK ${RX} ` +
      `e sul renderer ${DK}, adattati a Nintendo Switch.</li><li><strong>Questo port è gratuito.</strong> Non è permesso ` +
      'venderlo. Se hai pagato per averlo o per fartelo installare, sei stato truffato.</li><li><strong>I pacchetti ' +
      'condivisi con il gioco già dentro non provengono da questo progetto</strong>, e condividere il gioco così è ' +
      'illegale. Questa pagina non lo fa mai: devi fornire la tua copia.</li><li><strong>Gears of War è un marchio di ' +
      'Microsoft.</strong> Questo progetto <strong>non è affiliato a Epic Games, Microsoft o Nintendo</strong>.</li></ul>' +
      `<p><strong>Fonti ufficiali:</strong> solo questa pagina e il repository ${link(REPO, 'gears-nx')} su GitHub.</p>`,
    navPorts: 'I miei port',
    pagePorts: myPorts(`I miei altri port per Nintendo Switch, ognuno con il suo installer web:`, 'Repository GitHub', 'Installer web'),
    spzIntro:
      `<strong>Switch Port Zone</strong> è un server Discord creato da ${link(CHANSEY, 'ChanseyIsTheBest')} dedicato ai port ` +
      'per Nintendo Switch. Lì troverai altri port, guide su come farli e persone che li fanno, pronte ad aiutare.',
    spzRules: 'Regole del server',
    spzRule1: 'Solo in inglese.',
    spzRule2: 'Niente bullismo né trolling.',
    spzRule3: '<strong>Niente pirateria.</strong>',
    spzRule4: 'Usa ogni canale per il suo scopo: per esempio, chiedi i port in #request-ports.',
    spzRule5: 'Niente autopromozione (il tuo canale YouTube, il tuo server Discord, Ko-fi, PayPal, ecc.) senza permesso.',
    spzRule6: 'Niente spam.',
    spzRule7: 'Rispetta tutti i membri, così come gli amministratori e i moderatori.',
    spzRule8: 'Niente account secondari.',
    spzPiracy:
      '<strong>La pirateria non è permessa in nessuna forma.</strong> Non condividere né chiedere link per scaricare ' +
      'giochi. Usa solo i giochi estratti dai tuoi dischi.',
    spzPrompts:
      `<h3>Vuoi fare un port da Xbox 360 a Nintendo Switch?</h3><p>Usa ${link(PROMPT_PORT, 'questo prompt')}.</p><h3>Hai già un port da Xbox 360 a Nintendo Switch e vuoi migliorarne le prestazioni?</h3><p>Usa ${link(PROMPT_REBASE, "quest'altro prompt")}.</p>`,
    spzJoin: 'Unisciti a Switch Port Zone',
    crStevens: '<strong>StevensND</strong>: gears-nx, il port per Nintendo Switch, e questa pagina.',
    crBase: `<strong>ChanseyIsTheBest</strong>: ${B}, la base di questo port, e l'installer web da cui nasce questa pagina.`,
    crRexglue: `${RX}: l'SDK di ricompilazione Xbox 360 usato dalla base.`,
    crRenut: `<strong>masterspike52</strong>: ${RN}, il renderer di cui questa pagina esegue la catena degli shader.`,
    crDevkit: `<strong>fincs</strong> e ${link('https://devkitpro.org', 'devkitPro')}: deko3d, uam, libnx e gli strumenti per creare homebrew per Switch.`,
    crLibs: '<strong>XenosRecomp</strong>, <strong>DirectXShaderCompiler</strong>, <strong>SPIRV-Cross</strong>, <strong>Pyodide</strong>, <strong>LZ4</strong> e <strong>libmspack</strong>: gli strumenti eseguiti da questa pagina (vedi NOTICES.md).',
    crFont: '<strong>CGF Locust Resistance</strong> (Chris Garrett), font gratuito da dafont.com: il carattere del titolo.',
    crMicrosoft: '<strong>Epic Games</strong> e <strong>Microsoft</strong>: Gears of War. gears-nx è un progetto amatoriale non ufficiale.',
  },
  ko: {
    forwarderShotAlt: 'Gears Of War용 Sphaira의 바로가기 생성 화면. 주소 공간이 39-bit로 설정되어 있습니다.',
    menuTitle: '메뉴',
    menuOpen: '메뉴 열기',
    menuClose: '메뉴 닫기',
    menuInstaller: '설치 프로그램',
    menuHelp: '도움말',
    menuAbout: '정보',
    menuLinks: '링크',
    menuDisclaimer: '고지 사항',
    menuCredits: '제작진',
    navHowto: '설치 프로그램 사용법',
    navRequirements: '요구 사항',
    navControls: '조작법',
    navFaq: '자주 묻는 질문',
    navTrouble: '문제 해결',
    navReport: '버그 신고',
    navNews: '변경 내역',
    navMedia: '스크린샷 및 동영상',
    helpButton: '도움말',
    languageBar: '언어',
    backToSteps: '설치 프로그램으로 돌아가기',
    lead:
      '내 <strong>Xbox 360</strong> 사본으로 <strong>Gears of War</strong>의 <strong>Nintendo Switch</strong> ' +
      '패키지를 만듭니다. <span class="line">모든 작업은 <strong>이 브라우저에서</strong> 하며, 아무것도 업로드하지 않습니다.</span><br>' +
      `<strong>ChanseyIsTheBest</strong>의 ${B} 기반이며, ${RX} SDK와 ${DK} 렌더러를 사용합니다.`,
    step1: '1. 게임 파일 선택',
    gameName: 'Gears of War · Xbox 360 디스크',
    updateName: '타이틀 업데이트 5',
    chooseIso: '디스크 이미지 (.iso)',
    chooseFolder: '추출한 폴더',
    choosePackage: '업데이트 패키지',
    gameNotChosen: '아직 선택하지 않았습니다. 디스크의 <code>.iso</code> 파일, 또는 디스크를 추출한 폴더(<code>default.xex</code>와 <code>WarGame/</code>이 있는 폴더)를 선택하세요.',
    updateNotChosen: '아직 선택하지 않았습니다. 타이틀 업데이트 5의 <code>LIVE</code> 패키지, 그 패키지가 있는 폴더, 또는 추출한 폴더(<code>default.xexp</code>가 있는 폴더)를 선택하세요.',
    ownCopy:
      '<span class="own"><strong>중요:</strong> 본인의 콘솔에서 덤프한 본인 소유의 사본이 필요합니다: Gears of War의 <strong>Xbox 360 디스크</strong>' +
      '<strong>와 타이틀 업데이트 5</strong>.</span><span class="shas"><span class="sha">올바른 <code>.iso</code>의 SHA-256: ' + ISO_SHA + '</span>' +
      '<span class="sha">' + '올바른 <code>default.xex</code>의 SHA-256: ' + XEX_SHA + '</span>' +
      '<span class="sha">' + '올바른 <code>default.xexp</code>의 SHA-256: ' + XEXP_SHA + '</span></span>',
    step2: '2. 패키지 만들기',
    step2First: '게임을 처음 설치한다면 다음을 사용하세요:',
    create: 'gears-nx.zip 만들기',
    step2Update: '게임이 이미 설치되어 있고 업데이트만 하려면(게임 프로그램과 gears.toml; 셰이더와 세이브 데이터는 그대로 유지됩니다) 다음을 사용하세요:',
    createUpdate: 'gears-nx-update.zip 만들기',
    step2Needs: '둘 다 1단계에서 고른 디스크와 타이틀 업데이트가 필요합니다. 전체 패키지는 이것으로 셰이더를 만들고, 업데이트는 확인만 하므로 몇 초면 끝납니다.',
    step3: '3. Switch에 복사하기',
    step3Extract:
      '다운로드한 <code>.zip</code>을 <strong>SD 카드의 루트</strong>에 압축 해제하세요: ' +
      '<code>switch/gears-nx/</code>가 만들어집니다. 업데이트할 때는 업데이트 zip의 두 파일을 이 폴더에 복사하세요.',
    step3Start:
      'HOME 메뉴에서 <strong>Gears Of War</strong> 바로가기로 게임을 시작하세요. 아직 없다면 ' +
      `${SPHAIRA}에서 만드세요: 게임을 찾아 X를 누르고 <strong>바로가기 설치</strong>를 선택한 뒤, ` +
      '<strong>주소 공간</strong>을 <strong>39-bit</strong>로 설정하고 <strong>바로가기 생성</strong>을 선택하세요.',
    step3Shaders: '셰이더는 이미 패키지에 들어 있습니다: 첫 실행 때 불러오기만 하고 컴파일하지 않습니다.',
    filesChosen: '{what}: 파일 {count}개, {size}',
    checkingXex: 'default.xex 확인 중...',
    noXex: 'default.xex가 없습니다: 디스크를 추출한 폴더 또는 디스크 이미지를 선택하세요.',
    unsupportedXex: '이 default.xex는 이 릴리스에서 지원하지 않습니다. SHA-256: {hash}',
    missingFiles: '파일이 없습니다({list}): 추출한 게임 전체를 선택하세요.',
    gameSupported: 'Gears of War ({edition}), 지원됨.',
    notIso: '{name}은(는) Xbox 360 디스크 이미지가 아닙니다.',
    checkingUpdate: '업데이트 확인 중...',
    noUpdateRelease: '이 릴리스는 타이틀 업데이트를 사용하지 않습니다.',
    updateSupported: '타이틀 업데이트 5, 지원됨.',
    shaXex: 'default.xex SHA-256',
    shaIso: '.iso SHA-256',
    shaXexp: 'default.xexp SHA-256',
    shaWorking: '계산 중… {percent} %',
    shaRight: '✓ 일치',
    shaOther: '기준값과 다름 (다른 덤프: default.xex가 호환되므로 그래도 작동합니다)',
    shaMake: '계산하기',
    notPackage: '{name}은(는) Xbox 360 패키지가 아닙니다: 업데이트 파일 자체(TU_...와 같은 이름의 LIVE 패키지)를 선택하세요.',
    noXexp: '이 폴더에는 default.xexp도 업데이트 패키지도 없습니다.',
    noStreaming: '이 브라우저는 다운로드를 스트리밍할 수 없습니다(서비스 워커 없음). 최신 Chrome, Edge 또는 Firefox를 사용하세요.',
    preparing: '준비 중...',
    working: '{name} 만드는 중...',
    downloadStarted: '다운로드 시작: {name}, 약 {size}. 끝날 때까지 이 페이지를 열어 두세요.',
    ready: '{name} 준비 완료.',
    finished: '{seconds}초 만에 완료: {name}, {size}.',
    failed: '실패했습니다.',
    error: '오류: {message}',
    sourceCode: '소스 코드',
    signature: 'StevensND의 프로젝트',
    legal:
      'Gears of War는 Microsoft Corporation의 상표입니다. 배경 이미지는 © Microsoft Corporation 및 Epic Games의 것입니다. ' +
      'Xbox 360은 Microsoft의 상표이며, Nintendo Switch는 Nintendo의 상표입니다. gears-nx는 팬이 만든 비공식 프로젝트로, ' +
      'Epic Games, Microsoft, Nintendo와 관련이 없으며 이들의 보증이나 후원을 받지 않습니다. 이 사이트는 게임 데이터나 셰이더를 ' +
      '호스팅하거나 배포하지 않습니다: 파일은 브라우저 안에서만 읽히고 절대 업로드되지 않으며, 모든 것은 내 컴퓨터에서 만들어집니다. ' +
      '합법적으로 얻은 본인 소유의 게임 사본이 필요합니다.',
    pageHowto:
      '<h3>시작하기 전에</h3><ul><li>Gears of War Xbox 360 디스크를 <code>.iso</code>로 덤프하거나 폴더로 추출하세요' +
      '(<code>default.xex</code>와 <code>WarGame/</code>이 있어야 합니다).</li><li>같은 콘솔에서 타이틀 업데이트 5를 받으세요: ' +
      '<code>LIVE</code> 패키지(<code>TU_...</code>와 같은 이름) 또는 그것을 추출한 폴더.</li>' +
      '<li>컴퓨터에서 최신 Chrome, Edge 또는 Firefox를 사용하세요. 패키지를 만드는 데 시간이 걸립니다: 셰이더를 컴퓨터의 모든 ' +
      '코어로 컴파일하기 때문입니다.</li></ul>' +
      '<h3>단계별 안내</h3><ol><li>1단계에서 디스크(이미지 또는 폴더)를 선택하세요. 지원되면 해당 줄이 초록색으로 바뀝니다.</li>' +
      '<li>두 번째 줄에서 타이틀 업데이트 5를 선택하세요.</li><li>2단계에서 처음이라면 <strong>gears-nx.zip 만들기</strong>를, ' +
      '이미 설치된 게임을 업데이트하려면 <strong>gears-nx-update.zip 만들기</strong>를 선택하세요. zip은 만들어지는 동안 ' +
      '다운로드됩니다: 끝날 때까지 페이지를 열어 두세요.</li><li>zip을 SD 카드의 루트에 압축 해제하고 Gears Of War 바로가기로 ' +
      '게임을 시작하세요.</li></ol>',
    pageRequirements:
      '<h3>필요한 것</h3><ul><li><strong>Atmosphère</strong> 같은 커스텀 펌웨어로 홈브루를 실행할 수 있는 Nintendo Switch.</li>' +
      '<li>본인의 콘솔에서 덤프한 본인 소유의 <strong>Gears of War Xbox 360 디스크</strong>와 <strong>타이틀 업데이트 5</strong>.</li>' +
      '<li>게임 전체를 위한 SD 카드의 여유 공간(수 GB), 그리고 zip을 위한 컴퓨터의 같은 크기의 여유 공간.</li>' +
      '<li>최신 브라우저가 있는 컴퓨터.</li></ul>' +
      '<h3>실행 방법</h3><p>HOME 메뉴에서, <strong>주소 공간</strong>을 <strong>39-bit</strong>로 설정해 Sphaira에서 만든 ' +
      '<strong>Gears Of War</strong> 바로가기로 실행합니다.</p>',
    pageControls:
      '<p>Switch 컨트롤러는 Xbox 360 컨트롤러처럼 작동하며, 각 버튼은 글자 그대로 대응합니다: Switch의 A는 Xbox의 A입니다.</p>' +
      controls(['Xbox 360', 'Switch', '동작'], { 'Left stick': '왼쪽 스틱', 'Right stick': '오른쪽 스틱', 'D-pad': '방향 버튼' },
        ['이동', '카메라', '조준', '발사', '엄폐, 로디 런, 회피', '근접 공격', '재장전, 사용, 줍기', '관심 지점 보기',
          '전술 화면', '액티브 리로드', '무기 선택', '일시 정지', '목표']) +
      `<h3>자이로 조준</h3><p>컨트롤러를 움직여서 조준할 수도 있습니다(자이로). 기본값은 <strong>꺼짐</strong>입니다: 게임의 컨트롤러 옵션에 있는 <strong>GIROSCOPIO</strong> 줄에서 켜거나, <code>switch/gears-nx/gears.toml</code>에서 <code>gears_gyro_aiming = "aim"</code>(ZL을 누르고 있는 동안) 또는 <code>"always"</code>(항상)로 설정하세요.</p>`,
    pageFaq:
      '<h3>왜 본인 소유의 사본이 필요한가요?</h3><p>이 페이지는 게임의 어떤 부분도 호스팅하거나 보내지 않습니다: 내가 가진 사본으로 ' +
      '브라우저 안에서 패키지를 만듭니다.</p><h3>어떤 판이 작동하나요?</h3><p><strong>타이틀 업데이트 5</strong>를 적용한 ' +
      '<strong>Xbox 360 디스크</strong>만 작동합니다. 페이지가 둘 다 확인하고, 맞지 않는 파일이 있으면 알려 줍니다.</p>' +
      '<h3>업로드되는 것이 있나요?</h3><p>아니요. 파일은 브라우저 안에서만 읽히고 zip은 바로 내 컴퓨터에 저장됩니다.</p>' +
      '<h3>어떻게 업데이트하나요?</h3><p>이 페이지에서 <code>gears-nx-update.zip</code>을 만들고 두 파일을 SD 카드의 <code>switch/gears-nx/</code>에 복사해 기존 파일을 바꾸세요. ' +
      '새 프로그램과 <code>gears.toml</code>이 들어 있으며(설정은 기본값으로 돌아갑니다), 콘솔에 있는 셰이더와 세이브 데이터는 그대로 유지됩니다.</p>' +
      '<h3>셰이더가 무엇인가요?</h3><p>GPU를 위한 작은 프로그램입니다. 이 페이지는 내 게임 파일로 셰이더를 만들고 패키지를 만드는 ' +
      '동안 Switch용으로 컴파일하므로, 첫 실행 때는 불러오기만 합니다.</p>' +
      '<h3>설정은 어디에 있나요?</h3><p>게임이 첫 실행 때 <code>switch/gears-nx/gears.toml</code>을 만듭니다.</p>' +
      '<h3>게임에 "Disc Read Error"가 표시되는 이유는?</h3><p>게임이 자기 파일 중 하나를 읽지 못했습니다. 파일이 없거나 불완전합니다. 게임을 직접 조립했을 때(Releases의 NRO만 다른 곳의 파일과 함께 쓰거나, 타이틀 업데이트 5의 <code>update/</code> 폴더 없이), 또는 zip을 SD 카드에 완전히 압축 해제하거나 복사하지 않았을 때 생깁니다. <a href="#troubleshooting">문제 해결</a>을 보세요.</p>' +
      `<h3>Xbox 360 게임을 Nintendo Switch로 포팅하고 싶으신가요?</h3><p>${link(PROMPT_PORT, '이 프롬프트')}를 사용하세요.</p>` +
      `<h3>이미 만든 Xbox 360 → Nintendo Switch 포트가 있고 성능을 개선하고 싶으신가요?</h3><p>${link(PROMPT_REBASE, '이 다른 프롬프트')}를 사용하세요.</p>`,
    pageTrouble:
      '<h3>페이지가 내 디스크를 받아들이지 않아요</h3><p>Xbox 360 디스크 전체가 필요합니다: <code>.iso</code> 또는 추출한 폴더 전체. ' +
      '다른 판이나 불완전한 사본은 거부되며, 페이지가 무엇이 빠졌는지 알려 줍니다.</p>' +
      '<h3>페이지가 내 업데이트를 받아들이지 않아요</h3><p>같은 게임의 타이틀 업데이트 5여야 합니다: 그 <code>LIVE</code> 패키지, ' +
      '또는 <code>default.xexp</code>가 있는 폴더.</p><h3>다운로드가 멈춰요</h3><p>끝날 때까지 페이지를 열어 두고 컴퓨터가 ' +
      '절전 모드로 들어가지 않게 하세요. zip을 위한 여유 공간이 충분한지도 확인하세요.</p>' +
      '<h3>게임이 시작되지 않아요</h3><p><code>switch/gears-nx/</code>가 SD 카드의 루트에 있는지, 바로가기의 ' +
      '<strong>주소 공간</strong>이 <strong>39-bit</strong>인지 확인하세요.</p><h3>로딩 중 "Disc Read Error"</h3><p>게임 파일이 없거나 손상되었습니다. 이 페이지에서 디스크와 타이틀 업데이트 5로 <code>gears-nx.zip</code>을 다시 만들고, SD 카드의 루트에 전부 압축 해제해 기존 파일을 덮어쓰세요. Releases의 NRO만 쓰지 마세요. 계속되면 <code>switch/gears-nx/gears.toml</code>에 <code>log_level = "warning"</code>와 <code>log_file_writer = true</code>를 추가하고 다시 재현한 뒤 <code>switch/gears-nx/logs/rex/</code>의 파일을 ' + link(ISSUES, '보고') + '와 함께 보내세요.</p><p>다른 문제가 있나요? ' +
      '<a href="#report">버그 신고</a>를 보세요.</p>',
    pageReport:
      `<p>버그를 찾았나요? ${link(ISSUES, 'GitHub')}에 이슈를 열어 주세요. 다음 내용을 포함해 주세요:</p><ul><li>설치한 ` +
      'gears-nx의 버전.</li><li>독 모드인지 휴대 모드인지.</li><li>문제가 생기기 직전에 무엇을 하고 있었는지, 그리고 다시 ' +
      '일어나는지.</li><li><code>switch/gears-nx/logs/</code>의 파일(있다면).</li><li>보이거나 들리는 문제라면 사진이나 동영상.</li></ul>',
    pageNews: '<h3>1.0.1</h3><ul><li>화면 분할 협동: <strong>두 번째 컨트롤러의 Y</strong>를 눌러 플레이어 2로 로그인하세요. 그 전까지는 어떤 컨트롤러로도 플레이어 1을 조작합니다.</li><li>자이로 조준: Pro 컨트롤러의 좌우 회전 수정, 반전 옵션 추가, 화면 분할에서는 각 플레이어가 자신의 컨트롤러로 조준.</li><li>중남미 스페인어 (언어 아래의 지역 옵션).</li><li>renut_nx_ultimate_base의 수정 및 성능 개선.</li></ul><h3>1.0.0</h3><ul><li>첫 릴리스: <strong>Gears of War</strong>(Xbox 360, 타이틀 업데이트 5)의 Nintendo Switch 네이티브 포트.</li><li>이 페이지가 셰이더를 포함한 패키지 전체를 브라우저 안에서 만듭니다.</li></ul>',
    pageMedia: `<p>Switch에서 실행되는 gears-nx의 스크린샷과 동영상이 곧 여기에 올라옵니다. 그동안 ${link(YOUTUBE, 'YouTube')}에서 동영상을 볼 수 있습니다.</p>`,
    pageDisclaimer:
      `<ul><li><strong>gears-nx는 커뮤니티가 만든 포트입니다.</strong> ${B}(ChanseyIsTheBest), ${RX} SDK, ${DK} 렌더러를 ` +
      'Nintendo Switch에 맞게 적용해 만들었습니다.</li><li><strong>이 포트는 무료입니다.</strong> 판매는 허용되지 않습니다. 이 포트나 ' +
      '설치 대행에 돈을 냈다면 사기를 당한 것입니다.</li><li><strong>게임이 이미 들어 있는 채로 공유되는 패키지는 이 프로젝트에서 ' +
      '나온 것이 아니며</strong>, 그렇게 게임을 공유하는 것은 불법입니다. 이 페이지는 절대 그렇게 하지 않습니다: 본인의 사본을 직접 ' +
      '제공해야 합니다.</li><li><strong>Gears of War는 Microsoft의 상표입니다.</strong> 이 프로젝트는 <strong>Epic Games, ' +
      'Microsoft, Nintendo와 관련이 없습니다</strong>.</li></ul>' +
      `<p><strong>공식 출처:</strong> 이 페이지와 GitHub의 ${link(REPO, 'gears-nx')} 저장소뿐입니다.</p>`,
    navPorts: '내 포트',
    pagePorts: myPorts(`Nintendo Switch용 다른 포트들과 각각의 웹 설치 프로그램:`, 'GitHub 저장소', '웹 설치 프로그램'),
    spzIntro:
      `<strong>Switch Port Zone</strong>은 ${link(CHANSEY, 'ChanseyIsTheBest')}가 만든 Nintendo Switch 포트에 관한 Discord ` +
      '서버입니다. 더 많은 포트, 포트를 만드는 방법에 관한 가이드, 그리고 기꺼이 도와줄 포트 제작자들을 만날 수 있습니다.',
    spzRules: '서버 규칙',
    spzRule1: '영어만 사용합니다.',
    spzRule2: '괴롭힘이나 트롤링 금지.',
    spzRule3: '<strong>불법 복제 금지.</strong>',
    spzRule4: '각 채널을 용도에 맞게 사용하세요: 예를 들어 포트 요청은 #request-ports에서 하세요.',
    spzRule5: '허락 없이 자기 홍보(YouTube 채널, Discord 서버, Ko-fi, PayPal 등) 금지.',
    spzRule6: '스팸 금지.',
    spzRule7: '모든 멤버와 관리자, 모더레이터를 존중하세요.',
    spzRule8: '부계정 금지.',
    spzPiracy:
      '<strong>불법 복제는 어떤 형태로도 허용되지 않습니다.</strong> 게임 다운로드 링크를 공유하거나 요청하지 마세요. 본인의 ' +
      '디스크에서 덤프한 게임만 사용하세요.',
    spzPrompts:
      `<h3>Xbox 360 게임을 Nintendo Switch로 포팅하고 싶으신가요?</h3><p>${link(PROMPT_PORT, '이 프롬프트')}를 사용하세요.</p>` +
      `<h3>이미 만든 Xbox 360 → Nintendo Switch 포트가 있고 성능을 개선하고 싶으신가요?</h3><p>${link(PROMPT_REBASE, '이 다른 프롬프트')}를 사용하세요.</p>`,
    spzJoin: 'Switch Port Zone 참여하기',
    crStevens: '<strong>StevensND</strong>: Nintendo Switch 포트인 gears-nx와 이 페이지.',
    crBase: `<strong>ChanseyIsTheBest</strong>: 이 포트의 기반인 ${B}, 그리고 이 페이지의 바탕이 된 웹 설치 프로그램.`,
    crRexglue: `${RX}: 기반이 사용하는 Xbox 360 재컴파일 SDK.`,
    crRenut: `<strong>masterspike52</strong>: 이 페이지가 셰이더 변환 과정을 실행하는 렌더러 ${RN}.`,
    crDevkit: `<strong>fincs</strong>와 ${link('https://devkitpro.org', 'devkitPro')}: deko3d, uam, libnx 및 Switch 홈브루 제작 도구.`,
    crLibs: '<strong>XenosRecomp</strong>, <strong>DirectXShaderCompiler</strong>, <strong>SPIRV-Cross</strong>, <strong>Pyodide</strong>, <strong>LZ4</strong>, <strong>libmspack</strong>: 이 페이지가 실행하는 도구(NOTICES.md 참고).',
    crFont: '<strong>CGF Locust Resistance</strong>(Chris Garrett), dafont.com의 무료 글꼴: 제목 글꼴.',
    crMicrosoft: '<strong>Epic Games</strong>와 <strong>Microsoft</strong>: Gears of War. gears-nx는 팬이 만든 비공식 프로젝트입니다.',
  },
  'zh-Hant': {
    forwarderShotAlt: 'Sphaira 為 Gears Of War 建立前導程式的畫面，地址空間設為 39位。',
    menuTitle: '選單',
    menuOpen: '開啟選單',
    menuClose: '關閉選單',
    menuInstaller: '安裝程式',
    menuHelp: '說明',
    menuAbout: '關於',
    menuLinks: '連結',
    menuDisclaimer: '聲明',
    menuCredits: '製作名單',
    navHowto: '如何使用安裝程式',
    navRequirements: '需求',
    navControls: '操作方式',
    navFaq: '常見問題',
    navTrouble: '疑難排解',
    navReport: '回報錯誤',
    navNews: '更新記錄',
    navMedia: '截圖與影片',
    helpButton: '說明',
    languageBar: '語言',
    backToSteps: '返回安裝程式',
    lead:
      '用你自己的 <strong>Xbox 360</strong> 版本，製作 <strong>Gears of War</strong> 的 <strong>Nintendo Switch</strong> ' +
      '套件。<span class="line">一切都在<strong>這個瀏覽器</strong>中進行：不會上傳任何東西。</span><br>' +
      `本移植基於 <strong>ChanseyIsTheBest</strong> 的 ${B}，使用 ${RX} SDK 和 ${DK} 渲染器。`,
    step1: '1. 選擇遊戲檔案',
    gameName: 'Gears of War · Xbox 360 光碟',
    updateName: '遊戲更新 5（Title Update 5）',
    chooseIso: '光碟映像檔 (.iso)',
    chooseFolder: '已解壓的資料夾',
    choosePackage: '更新套件',
    gameNotChosen: '尚未選擇。光碟的 <code>.iso</code>，或解壓後的資料夾（內含 <code>default.xex</code> 和 <code>WarGame/</code>）。',
    updateNotChosen: '尚未選擇。遊戲更新 5 的 <code>LIVE</code> 套件、存放它的資料夾，或解壓後的資料夾（內含 <code>default.xexp</code>）。',
    ownCopy:
      '<span class="own"><strong>重要：</strong>你需要從自己的主機傾印的自有版本：Gears of War 的 <strong>Xbox 360 光碟</strong>' +
      '<strong>及其遊戲更新 5</strong>。</span><span class="shas"><span class="sha">正確 <code>.iso</code> 的 SHA-256：' + ISO_SHA + '</span>' +
      '<span class="sha">' + '正確 <code>default.xex</code> 的 SHA-256：' + XEX_SHA + '</span>' +
      '<span class="sha">' + '正確 <code>default.xexp</code> 的 SHA-256：' + XEXP_SHA + '</span></span>',
    step2: '2. 製作套件',
    step2First: '第一次安裝遊戲時，請使用：',
    create: '製作 gears-nx.zip',
    step2Update: '如果遊戲已經安裝，只想更新（遊戲程式和它的 gears.toml；你的著色器和存檔保持不變），請使用：',
    createUpdate: '製作 gears-nx-update.zip',
    step2Needs: '兩者都需要在步驟 1 選擇的光碟和遊戲更新。完整套件會用它們製作著色器；更新套件只會檢查它們，幾秒鐘就完成。',
    step3: '3. 複製到 Switch',
    step3Extract:
      '將下載的 <code>.zip</code> 解壓到 <strong>SD 卡的根目錄</strong>：會建立 <code>switch/gears-nx/</code>。' +
      '更新時，把更新 zip 中的兩個檔案複製到這個資料夾。',
    step3Start:
      '在 HOME 選單用 <strong>Gears Of War</strong> 前導程式啟動遊戲。如果還沒有，請在 ' +
      `${SPHAIRA} 中建立：找到遊戲，按 X，選擇<strong>安裝前導程式</strong>，將<strong>地址空間</strong>` +
      '設為 <strong>39位</strong>，然後選擇<strong>建立前導程式</strong>。',
    step3Shaders: '著色器已包含在套件中：第一次啟動時只會載入，不會編譯。',
    filesChosen: '{what}：{count} 個檔案，{size}',
    checkingXex: '正在檢查 default.xex...',
    noXex: '沒有 default.xex：請選擇光碟解壓後的資料夾，或光碟映像檔。',
    unsupportedXex: '此版本不支援這個 default.xex。它的 SHA-256：{hash}',
    missingFiles: '缺少檔案（{list}）：請選擇完整的已解壓遊戲。',
    gameSupported: 'Gears of War（{edition}），支援。',
    notIso: '{name} 不是 Xbox 360 光碟映像檔。',
    checkingUpdate: '正在檢查更新...',
    noUpdateRelease: '此版本不使用遊戲更新。',
    updateSupported: '遊戲更新 5，支援。',
    shaXex: 'default.xex 的 SHA-256',
    shaIso: '.iso 的 SHA-256',
    shaXexp: 'default.xexp 的 SHA-256',
    shaWorking: '計算中… {percent} %',
    shaRight: '✓ 正確',
    shaOther: '與參考值不同（其他傾印：default.xex 相容，所以仍可使用）',
    shaMake: '計算',
    notPackage: '{name} 不是 Xbox 360 套件：請選擇更新本身的檔案（名稱類似 TU_... 的 LIVE 套件）。',
    noXexp: '此資料夾中沒有 default.xexp，也沒有更新套件。',
    noStreaming: '此瀏覽器無法串流下載（沒有 Service Worker）。請使用最新版的 Chrome、Edge 或 Firefox。',
    preparing: '準備中...',
    working: '正在製作 {name}...',
    downloadStarted: '已開始下載：{name}，約 {size}。完成前請保持此頁面開啟。',
    ready: '{name} 已就緒。',
    finished: '{seconds} 秒內完成：{name}，{size}。',
    failed: '沒有成功。',
    error: '錯誤：{message}',
    sourceCode: '原始碼',
    signature: 'StevensND 的專案',
    legal:
      'Gears of War 是 Microsoft Corporation 的商標。背景圖片 © Microsoft Corporation 與 Epic Games。Xbox 360 是 Microsoft 的商標；' +
      'Nintendo Switch 是 Nintendo 的商標。gears-nx 是粉絲製作的非官方專案，與 Epic Games、Microsoft 或 Nintendo 無關，也未獲其認可或贊助。' +
      '本網站不託管也不散布遊戲資料或著色器：你的檔案只在瀏覽器中讀取，絕不會上傳，一切都在你自己的電腦上製作。' +
      '你需要合法取得的自有遊戲版本。',
    pageHowto:
      '<h3>開始之前</h3><ul><li>將你的 Gears of War Xbox 360 光碟傾印為 <code>.iso</code>，或解壓到資料夾' +
      '（必須包含 <code>default.xex</code> 和 <code>WarGame/</code>）。</li><li>從同一台主機取得遊戲更新 5：' +
      '<code>LIVE</code> 套件（名稱類似 <code>TU_...</code>）或其解壓後的資料夾。</li>' +
      '<li>在電腦上使用最新版的 Chrome、Edge 或 Firefox。製作套件需要一些時間：著色器會用電腦的所有核心編譯。</li></ul>' +
      '<h3>步驟</h3><ol><li>在第 1 步選擇光碟（映像檔或資料夾）。支援時，該列會變成綠色。</li>' +
      '<li>在第二列選擇遊戲更新 5。</li><li>在第 2 步，第一次請選擇<strong>製作 gears-nx.zip</strong>，' +
      '要更新已安裝的遊戲則選擇<strong>製作 gears-nx-update.zip</strong>。zip 會邊製作邊下載：完成前請保持頁面開啟。</li>' +
      '<li>將 zip 解壓到 SD 卡的根目錄，並用 Gears Of War 前導程式啟動遊戲。</li></ol>',
    pageRequirements:
      '<h3>你需要</h3><ul><li>可執行自製軟體的 Nintendo Switch，搭配 <strong>Atmosphère</strong> 等自訂韌體。</li>' +
      '<li>從自己的主機傾印的自有 <strong>Gears of War Xbox 360 光碟</strong>及其<strong>遊戲更新 5</strong>。</li>' +
      '<li>SD 卡上足夠放下整個遊戲的空間（數 GB），以及電腦上放 zip 的同等空間。</li><li>一台裝有最新瀏覽器的電腦。</li></ul>' +
      '<h3>如何啟動</h3><p>在 HOME 選單，用在 Sphaira 中以<strong>地址空間</strong>設為 <strong>39位</strong> 建立的 ' +
      '<strong>Gears Of War</strong> 前導程式啟動。</p>',
    pageControls:
      '<p>Switch 控制器如同 Xbox 360 控制器般運作，每個按鈕依其字母對應：Switch 的 A 就是 Xbox 的 A。</p>' +
      controls(['Xbox 360', 'Switch', '動作'], { 'Left stick': '左類比搖桿', 'Right stick': '右類比搖桿', 'D-pad': '十字鍵' },
        ['移動', '鏡頭', '瞄準', '射擊', '掩護、衝刺、閃避', '近戰', '換彈、使用、撿起', '查看關注點', '戰術畫面', '主動換彈',
          '選擇武器', '暫停', '目標']) +
      `<h3>陀螺儀瞄準</h3><p>你也可以移動控制器來瞄準（陀螺儀）。預設為<strong>關閉</strong>：請在遊戲本身的控制器選項中的 <strong>GIROSCOPIO</strong> 列開啟，或在 <code>switch/gears-nx/gears.toml</code> 中設定 <code>gears_gyro_aiming = "aim"</code>（按住 ZL 時）或 <code>"always"</code>（一直）。</p>`,
    pageFaq:
      '<h3>為什麼需要自己的版本？</h3><p>本頁面不託管也不傳送遊戲的任何部分：它在你的瀏覽器中，用你擁有的版本製作套件。</p>' +
      '<h3>哪個版本可以用？</h3><p>只有搭配<strong>遊戲更新 5</strong> 的 <strong>Xbox 360 光碟</strong>。頁面會檢查兩者，' +
      '如果有檔案不對會告訴你。</p><h3>會上傳任何東西嗎？</h3><p>不會。你的檔案只在瀏覽器中讀取，zip 會直接儲存到你的電腦。</p>' +
      '<h3>如何更新？</h3><p>在本頁面製作 <code>gears-nx-update.zip</code>，然後把其中的兩個檔案複製到 SD 卡的 <code>switch/gears-nx/</code>，取代舊的檔案。其中包含新的程式和它的 <code>gears.toml</code>（設定會回到預設值）；主機上已有的著色器和存檔保持不變。</p><h3>什麼是著色器？</h3><p>給 GPU 用的小程式。本頁面從你自己的遊戲檔案製作著色器，' +
      '並在製作套件時為 Switch 編譯，所以第一次啟動時只需載入。</p>' +
      '<h3>設定在哪裡？</h3><p>遊戲第一次啟動時會寫入 <code>switch/gears-nx/gears.toml</code>。</p>' +
      '<h3>為什麼遊戲顯示「Disc Read Error」？</h3><p>遊戲無法讀取它的某個檔案：檔案不見了或不完整。這會發生在手動組合遊戲時（只用 Releases 的 NRO 搭配其他來源的檔案，或缺少遊戲更新 5 的 <code>update/</code> 資料夾），或 zip 沒有完整解壓縮或複製到 SD 卡時。請看<a href="#troubleshooting">疑難排解</a>。</p>' +
      `<h3>想把 Xbox 360 遊戲移植到 Nintendo Switch 嗎？</h3><p>使用${link(PROMPT_PORT, '這個提示詞')}。</p>` +
      `<h3>已經有 Xbox 360 移植到 Nintendo Switch 的作品，並想提升它的效能嗎？</h3><p>使用${link(PROMPT_REBASE, '另一個提示詞')}。</p>`,
    pageTrouble:
      '<h3>頁面不接受我的光碟</h3><p>需要完整的 Xbox 360 光碟：<code>.iso</code> 或完整的已解壓資料夾。其他版本和不完整的版本會被拒絕，' +
      '頁面會指出缺少什麼。</p><h3>頁面不接受我的更新</h3><p>必須是同一款遊戲的遊戲更新 5：它的 <code>LIVE</code> 套件，' +
      '或含有 <code>default.xexp</code> 的資料夾。</p><h3>下載中斷</h3><p>完成前請保持頁面開啟、電腦不要休眠，' +
      '並確認有足夠空間存放 zip。</p><h3>遊戲無法啟動</h3><p>確認 <code>switch/gears-nx/</code> 位於 SD 卡的根目錄，' +
      '且前導程式的<strong>地址空間</strong>為 <strong>39位</strong>。</p><h3>載入時出現「Disc Read Error」</h3><p>遊戲的某個檔案不見了或已損壞。請在本頁用你的光碟和遊戲更新 5 重新製作 <code>gears-nx.zip</code>，並把它完整解壓縮到 SD 卡的根目錄，取代原有的檔案；不要只用 Releases 的 NRO。如果仍然發生，請在 <code>switch/gears-nx/gears.toml</code> 加入 <code>log_level = "warning"</code> 和 <code>log_file_writer = true</code>，重現一次，再把 <code>switch/gears-nx/logs/rex/</code> 的檔案附在' + link(ISSUES, '回報') + '中寄出。</p><p>其他問題？請看<a href="#report">回報錯誤</a>。</p>',
    pageReport:
      `<p>發現錯誤了嗎？請在 ${link(ISSUES, 'GitHub')} 開一個 issue，並附上：</p><ul><li>你安裝的 gears-nx 版本。</li>` +
      '<li>你是在底座模式還是手提模式遊玩。</li><li>問題發生前你正在做什麼，以及是否會再次發生。</li>' +
      '<li><code>switch/gears-nx/logs/</code> 中的檔案（如果有的話）。</li><li>如果是看得到或聽得到的問題，請附上照片或影片。</li></ul>',
    pageNews: '<h3>1.0.1</h3><ul><li>分割畫面合作：在<strong>第二個控制器上按 Y</strong> 讓玩家 2 登入。在那之前，任何控制器都操作玩家 1。</li><li>陀螺儀瞄準：修正 Pro 控制器的左右轉向，新增反轉選項，分割畫面時每位玩家以自己的控制器瞄準。</li><li>拉丁美洲西班牙語（語言下方的地區選項）。</li><li>來自 renut_nx_ultimate_base 的修正與效能改善。</li></ul><h3>1.0.0</h3><ul><li>首次發布：<strong>Gears of War</strong>（Xbox 360，遊戲更新 5）移植到 Nintendo Switch 的原生版本。</li><li>本頁面在你的瀏覽器中製作整個套件，包含著色器。</li></ul>',
    pageMedia: `<p>gears-nx 在 Switch 上執行的截圖和影片即將在此提供。在那之前，你可以在 ${link(YOUTUBE, 'YouTube')} 上看到影片。</p>`,
    pageDisclaimer:
      `<ul><li><strong>gears-nx 是社群製作的移植作品。</strong>它基於 ${B}（ChanseyIsTheBest）、${RX} SDK ` +
      `和 ${DK} 渲染器，並針對 Nintendo Switch 調整。</li><li><strong>本移植是免費的。</strong>不允許販售。如果你為它或為安裝它付了錢，` +
      '你被騙了。</li><li><strong>已內含遊戲而被分享的套件並非來自本專案</strong>，以那種方式分享遊戲是違法的。本頁面從不這樣做：' +
      '你必須提供自己的版本。</li><li><strong>Gears of War 是 Microsoft 的商標。</strong>本專案<strong>與 Epic Games、Microsoft 或 ' +
      'Nintendo 無關</strong>。</li></ul>' +
      `<p><strong>官方來源：</strong>只有本頁面和 GitHub 上的 ${link(REPO, 'gears-nx')} 儲存庫。</p>`,
    navPorts: '我的移植',
    pagePorts: myPorts(`我的其他 Nintendo Switch 移植作品，各自附有網頁安裝程式：`, 'GitHub 儲存庫', '網頁安裝程式'),
    spzIntro:
      `<strong>Switch Port Zone</strong> 是由 ${link(CHANSEY, 'ChanseyIsTheBest')} 建立、關於 Nintendo Switch 移植的 Discord 伺服器。` +
      '你會在那裡找到更多移植作品、製作移植的指南，以及樂於幫忙的移植作者。',
    spzRules: '伺服器規則',
    spzRule1: '僅限英文。',
    spzRule2: '禁止霸凌或釣魚挑釁。',
    spzRule3: '<strong>禁止盜版。</strong>',
    spzRule4: '依用途使用各頻道：例如，請在 #request-ports 請求移植。',
    spzRule5: '未經許可禁止自我宣傳（你的 YouTube 頻道、Discord 伺服器、Ko-fi、PayPal 等）。',
    spzRule6: '禁止洗版。',
    spzRule7: '尊重每位成員，以及管理員和版主。',
    spzRule8: '禁止分身帳號。',
    spzPiracy: '<strong>不允許任何形式的盜版。</strong>不要分享或索取遊戲的下載連結。只使用從自己光碟傾印的遊戲。',
    spzPrompts:
      `<h3>想把 Xbox 360 遊戲移植到 Nintendo Switch 嗎？</h3><p>使用${link(PROMPT_PORT, '這個提示詞')}。</p>` +
      `<h3>已經有 Xbox 360 移植到 Nintendo Switch 的作品，並想提升它的效能嗎？</h3><p>使用${link(PROMPT_REBASE, '另一個提示詞')}。</p>`,
    spzJoin: '加入 Switch Port Zone',
    crStevens: '<strong>StevensND</strong>：Nintendo Switch 移植 gears-nx，以及本頁面。',
    crBase: `<strong>ChanseyIsTheBest</strong>：${B}，本移植的基礎，以及本頁面所源自的網頁安裝程式。`,
    crRexglue: `${RX}：基礎所使用的 Xbox 360 重新編譯 SDK。`,
    crRenut: `<strong>masterspike52</strong>：${RN}，本頁面執行其著色器流程的渲染器。`,
    crDevkit: `<strong>fincs</strong> 和 ${link('https://devkitpro.org', 'devkitPro')}：deko3d、uam、libnx 以及製作 Switch 自製軟體的工具。`,
    crLibs: '<strong>XenosRecomp</strong>、<strong>DirectXShaderCompiler</strong>、<strong>SPIRV-Cross</strong>、<strong>Pyodide</strong>、<strong>LZ4</strong> 和 <strong>libmspack</strong>：本頁面執行的工具（見 NOTICES.md）。',
    crFont: '<strong>CGF Locust Resistance</strong>（Chris Garrett），dafont.com 的免費字型：標題字型。',
    crMicrosoft: '<strong>Epic Games</strong> 和 <strong>Microsoft</strong>：Gears of War。gears-nx 是粉絲製作的非官方專案。',
  },
};

let current = 'en';

export function setLanguage(code) {
  current = TEXTS[code] ? code : 'en';
}

export function getLanguage() {
  return current;
}

// The saved choice, else the browser's first language the page has, else English. Spanish from anywhere but Spain is
// the Latin American one (es-MX), and any Chinese is the Traditional Chinese of the disc.
export function preferredLanguage(saved) {
  if (saved && TEXTS[saved]) return saved;
  for (const tag of navigator.languages || [navigator.language || 'en']) {
    const [lang, region] = String(tag).toLowerCase().split('-');
    if (lang === 'es') return region && region !== 'es' ? 'es-MX' : 'es';
    if (lang === 'zh') return 'zh-Hant';
    if (TEXTS[lang]) return lang;
  }
  return 'en';
}

export function t(key, params = {}) {
  const text = TEXTS[current][key] ?? TEXTS.en[key] ?? key;
  return text.replace(/\{(\w+)\}/g, (m, name) => (name in params ? String(params[name]) : m));
}

export function formatSize(bytes) {
  return bytes >= 1 << 30 ? `${(bytes / (1 << 30)).toFixed(2)} GB` : `${(bytes / (1 << 20)).toFixed(0)} MB`;
}
