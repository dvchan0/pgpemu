const canvas = document.getElementById('screen');
const ctx = canvas.getContext('2d');
const subtitle = document.getElementById('subtitle');
const details = document.getElementById('details');
const sceneButtons = document.getElementById('sceneButtons');

const scenes = [
  {
    key: 'boot',
    title: 'Boot',
    state: 'Booting PGPEMU',
    theme: ['#12233f', '#09101d'],
    accent: '#6ee7ff',
    subtitle: 'Device startup screen.',
    details: [
      ['Device', 'YellowPGP'],
      ['MAC', '7c:bb:8a:24:88:3e'],
      ['Status', 'Initializing display output'],
    ],
  },
  {
    key: 'ready',
    title: 'Ready',
    state: 'Advertising',
    theme: ['#143f2a', '#071613'],
    accent: '#85f7ae',
    subtitle: 'Waiting for a phone to connect.',
    details: [
      ['Status', 'Ready'],
      ['Bluetooth', 'Advertising'],
      ['Connections', '0 / 4'],
    ],
  },
  {
    key: 'pokemon',
    title: 'Pokemon',
    state: 'Pokemon in range',
    theme: ['#12393a', '#061011'],
    accent: '#67f5d1',
    subtitle: 'Autocatch prompt from a green LED pattern.',
    details: [
      ['Action', 'Autocatch armed'],
      ['Confidence', 'High'],
      ['Response', 'Button press queued'],
    ],
  },
  {
    key: 'pokestop',
    title: 'Pokestop',
    state: 'Pokestop in range',
    theme: ['#193a73', '#07101c'],
    accent: '#7cb4ff',
    subtitle: 'Spin prompt from a blue LED pattern.',
    details: [
      ['Action', 'Autospin armed'],
      ['Confidence', 'High'],
      ['Response', 'Button press queued'],
    ],
  },
  {
    key: 'caught',
    title: 'Caught',
    state: 'Pokemon caught',
    theme: ['#0d5831', '#06110c'],
    accent: '#91ff9f',
    subtitle: 'Success animation after the catch sequence.',
    details: [
      ['Result', 'Caught'],
      ['Balls', '3 shakes'],
      ['Scene', 'Green flash'],
    ],
  },
  {
    key: 'fled',
    title: 'Fled',
    state: 'Pokemon fled',
    theme: ['#5b164b', '#13080f'],
    accent: '#ff87e6',
    subtitle: 'Failure animation after the catch sequence.',
    details: [
      ['Result', 'Fled'],
      ['Balls', '3 shakes'],
      ['Scene', 'Pink flash'],
    ],
  },
  {
    key: 'bag-full',
    title: 'Bag full',
    state: 'Bag is full',
    theme: ['#7a2020', '#1a0909'],
    accent: '#ff8d8d',
    subtitle: 'Error state from a white Pokestop pattern.',
    details: [
      ['Result', 'Spin blocked'],
      ['State', 'Bag full'],
      ['Action', 'Alert shown'],
    ],
  },
  {
    key: 'balls-empty',
    title: 'Empty balls',
    state: 'Pokeballs empty',
    theme: ['#7b2d18', '#1a0c08'],
    accent: '#ffb07e',
    subtitle: 'Error state when catching cannot continue.',
    details: [
      ['Result', 'Catch blocked'],
      ['State', 'Balls empty'],
      ['Action', 'Alert shown'],
    ],
  },
  {
    key: 'box-full',
    title: 'Box full',
    state: 'Pokemon box full',
    theme: ['#77342b', '#160c0a'],
    accent: '#ff9a84',
    subtitle: 'Error state when the box cannot take another catch.',
    details: [
      ['Result', 'Catch blocked'],
      ['State', 'Box full'],
      ['Action', 'Alert shown'],
    ],
  },
  {
    key: 'items',
    title: 'Items',
    state: 'Got items from Pokestop',
    theme: ['#1f3f75', '#08111d'],
    accent: '#7db6ff',
    subtitle: 'Pokestop reward success screen.',
    details: [
      ['Result', 'Items received'],
      ['Visual', 'Blue flash'],
      ['State', 'Spin complete'],
    ],
  },
  {
    key: 'unknown',
    title: 'Unknown',
    state: 'Unhandled pattern',
    theme: ['#48515d', '#10141a'],
    accent: '#c0cad8',
    subtitle: 'Fallback state for anything not recognized.',
    details: [
      ['Result', 'Pattern not mapped'],
      ['Mode', 'Fallback'],
      ['Action', 'Check logs'],
    ],
  },
];

const stateIndexByKey = new Map(scenes.map((scene, index) => [scene.key, index]));
let activeScene = 0;
let animationStart = performance.now();

function resizeCanvas() {
  const ratio = window.devicePixelRatio || 1;
  const cssWidth = canvas.clientWidth;
  const cssHeight = canvas.clientHeight;
  canvas.width = Math.round(cssWidth * ratio);
  canvas.height = Math.round(cssHeight * ratio);
  ctx.setTransform(ratio, 0, 0, ratio, 0, 0);
  render();
}

function roundedRect(x, y, w, h, r) {
  ctx.beginPath();
  ctx.moveTo(x + r, y);
  ctx.arcTo(x + w, y, x + w, y + h, r);
  ctx.arcTo(x + w, y + h, x, y + h, r);
  ctx.arcTo(x, y + h, x, y, r);
  ctx.arcTo(x, y, x + w, y, r);
  ctx.closePath();
}

function drawLabelPill(text, x, y, width, fill) {
  ctx.fillStyle = fill;
  roundedRect(x, y, width, 20, 10);
  ctx.fill();
  ctx.fillStyle = '#08111a';
  ctx.font = 'bold 11px Segoe UI, sans-serif';
  ctx.textAlign = 'center';
  ctx.textBaseline = 'middle';
  ctx.fillText(text, x + width / 2, y + 10);
}

function drawScene(scene) {
  const width = canvas.clientWidth;
  const height = canvas.clientHeight;
  const glow = Math.sin((performance.now() - animationStart) / 420) * 0.5 + 0.5;

  const background = ctx.createLinearGradient(0, 0, 0, height);
  background.addColorStop(0, scene.theme[0]);
  background.addColorStop(1, scene.theme[1]);
  ctx.fillStyle = background;
  ctx.fillRect(0, 0, width, height);

  const radial = ctx.createRadialGradient(width * 0.5, height * 0.34, 6, width * 0.5, height * 0.34, Math.max(width, height) * 0.7);
  radial.addColorStop(0, `rgba(255,255,255,${0.12 + glow * 0.08})`);
  radial.addColorStop(0.4, `${scene.accent}55`);
  radial.addColorStop(1, 'rgba(0,0,0,0)');
  ctx.fillStyle = radial;
  ctx.fillRect(0, 0, width, height);

  ctx.fillStyle = 'rgba(255,255,255,0.08)';
  roundedRect(10, 10, width - 20, height - 20, 16);
  ctx.strokeStyle = 'rgba(255,255,255,0.08)';
  ctx.lineWidth = 1;
  ctx.stroke();

  drawLabelPill('PGPEMU', 16, 16, 48, scene.accent);

  ctx.fillStyle = '#eaf1ff';
  ctx.font = 'bold 18px Segoe UI, sans-serif';
  ctx.textAlign = 'left';
  ctx.textBaseline = 'alphabetic';
  wrapText(scene.state, 16, 66, width - 32, 19, 18);

  ctx.fillStyle = '#b7c7dc';
  ctx.font = '12px Segoe UI, sans-serif';
  wrapText(scene.subtitle, 16, 90, width - 32, 15, 12);

  const barWidth = Math.max(28, Math.min(width - 32, 120 + Math.sin((performance.now() - animationStart) / 300) * 14));
  ctx.fillStyle = scene.accent;
  roundedRect(16, height - 42, barWidth, 10, 5);
  ctx.fill();

  ctx.fillStyle = 'rgba(255,255,255,0.8)';
  ctx.font = '10px Segoe UI, sans-serif';
  ctx.fillText('status preview', 16, height - 22);
}

function wrapText(text, x, y, maxWidth, lineHeight, fontSize) {
  ctx.font = `bold ${fontSize}px Segoe UI, sans-serif`;
  const words = text.split(/\s+/);
  let line = '';
  let currentY = y;
  for (const word of words) {
    const test = line ? `${line} ${word}` : word;
    if (ctx.measureText(test).width > maxWidth && line) {
      ctx.fillText(line, x, currentY);
      line = word;
      currentY += lineHeight;
    } else {
      line = test;
    }
  }
  if (line) {
    ctx.fillText(line, x, currentY);
  }
}

function renderSidebar(scene) {
  subtitle.textContent = scene.subtitle;
  details.innerHTML = scene.details.map(([label, value]) => `
    <div class="detail-row"><span>${label}</span><strong>${value}</strong></div>
  `).join('');

  sceneButtons.querySelectorAll('button').forEach((button, index) => {
    button.classList.toggle('active', index === activeScene);
  });
}

function setScene(index, replay = false) {
  activeScene = (index + scenes.length) % scenes.length;
  if (replay) {
    animationStart = performance.now();
  }
  renderSidebar(scenes[activeScene]);
  render();
}

function render() {
  drawScene(scenes[activeScene]);
}

function buildButtons() {
  scenes.forEach((scene, index) => {
    const button = document.createElement('button');
    button.type = 'button';
    button.textContent = `${index + 1}. ${scene.title}`;
    button.addEventListener('click', () => setScene(index, true));
    sceneButtons.appendChild(button);
  });
}

window.addEventListener('resize', resizeCanvas);
window.addEventListener('keydown', (event) => {
  if (event.key === 'ArrowRight') {
    setScene(activeScene + 1, true);
  } else if (event.key === 'ArrowLeft') {
    setScene(activeScene - 1, true);
  } else if (event.key === ' ') {
    event.preventDefault();
    setScene(activeScene, true);
  } else if (/^[1-9]$/.test(event.key)) {
    setScene(Number(event.key) - 1, true);
  } else if (event.key === '0') {
    setScene(9, true);
  }
});

buildButtons();
renderSidebar(scenes[activeScene]);
resizeCanvas();
setInterval(render, 60);