const get = selector => document.querySelector(selector);
const video = get('video');
get('#direct').hidden = true;
const slider = get('input');
const play = get('#play');
const dialog = get('dialog');
const caption = get('#caption');
// Frame ranges in the 24 fps loop, including both endpoints.
const lines = [
  [3, 59, '“I told her it was a very small horse.”'],
  [60, 79, '“Liar.”'],
  [286, 317, '“How small?”'],
  [501, 548, '“It was my horse.”']
];
const reduce = matchMedia('(prefers-reduced-motion:reduce)');
const clock = t => [Math.floor(t / 60), Math.floor(t % 60)]
  .map(n => String(n).padStart(2,'0')).join(':');
function start() {
  video.play().catch(() => {
    if (video.paused) get('#direct').hidden = false;
    update();
  });
}
video.onplaying = () => { get('#direct').hidden = true; };
video.onerror = () => { get('#direct').hidden = false; };
function update() {
  const playing = !video.paused;
  play.setAttribute('aria-label', playing ? 'Pause film' : 'Play film');
  play.querySelector('path').setAttribute('d', playing ? 'M6 4H10V20H6Z M14 4H18V20H14Z' : 'M7 4 20 12 7 20Z');
  slider.value = video.currentTime;
  slider.style.setProperty('--progress', 100 * slider.value / slider.max + '%');
  get('#time').textContent = clock(video.currentTime);
  const frame = Math.floor(video.currentTime * 24);
  caption.textContent = lines.find(([start,end]) => frame >= start && frame <= end)?.[2] ?? '';
  document.body.classList.toggle('insert', frame >= 144 && frame < 1540);
  document.body.classList.toggle('gameplay', frame >= 600 && frame < 1540);
  if (frame >= 600 && frame < 1540) {
    const race = frame >= 1040;
    get('#game em').textContent = race ? 'Horse Race' : 'Trivia';
    get('#game p').textContent = race ? 'Tap left and right to gallop. Twist the Knob to race the phones.' :
      'Twist to pick a category. Everyone answers on their phone.';
  }
  document.body.classList.toggle('pub', frame >= 240 && frame < 414);
  document.body.classList.toggle('verdict', frame >= 486 && frame < 552);
}
reduce.onchange = () => { if (reduce.matches) video.pause(); };
video.onloadedmetadata = () => {
  slider.max = video.duration;
  get('#duration').textContent = clock(video.duration);
  update();
};
video.onplay = video.onpause = video.ontimeupdate = update;
play.onclick = () => video.paused ? start() : video.pause();
const sound = get('#sound');
let firstListen = true;
video.onvolumechange = () => {
  sound.textContent = video.muted ? 'Unmute' : 'Mute';
  sound.removeAttribute('aria-label');
};
sound.onclick = () => {
  video.muted = !video.muted;
  if (firstListen && !video.muted) {
    firstListen = false;
    video.currentTime = 0;
    start();
  }
};
slider.oninput = () => { video.currentTime = Number(slider.value); update(); };
const cinema = get('#cinema');
cinema.onclick = () => {
  const clean = document.body.classList.toggle('clean');
  get('header').inert = clean;
  cinema.setAttribute('aria-pressed',clean);
  cinema.setAttribute('aria-label',clean ? 'Show titles' : 'Hide titles');
};
let resume;
get('#about').onclick = () => {
  resume = !video.paused;
  video.pause();
  dialog.showModal();
};
dialog.onclose = () => { if (resume) start(); };
if (!reduce.matches && !navigator.connection?.saveData) start();
