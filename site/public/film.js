const get = selector => document.querySelector(selector);
const video = get('video');
const slider = get('input');
const play = get('#play');
const dialog = get('dialog');
const portrait = matchMedia('(orientation:portrait)');
const reduce = matchMedia('(prefers-reduced-motion:reduce)');
const clock = t => '00:' + String(Math.floor(t)).padStart(2,'0');
function start() {
  video.play().catch(() => update());
}
function update() {
  const playing = !video.paused;
  play.setAttribute('aria-label', playing ? 'Pause film' : 'Play film');
  play.querySelector('path').setAttribute('d', playing ? 'M6 4H10V20H6Z M14 4H18V20H14Z' : 'M7 4 20 12 7 20Z');
  slider.value = video.currentTime;
  slider.style.setProperty('--progress', 100 * slider.value / slider.max + '%');
  get('#time').textContent = clock(video.currentTime);
  document.body.classList.toggle('insert', video.currentTime > 5 && video.currentTime < 17);
}
function loadFilm() {
  const t = video.currentTime;
  const autoplay = video.src ? !video.paused : !reduce.matches && !navigator.connection?.saveData;
  const base = portrait.matches ? 'media/portrait' : 'media/film';
  video.poster = base+'.jpg';
  video.preload = autoplay ? 'auto' : 'none';
  video.src = base+'.mp4';
  if (t) video.currentTime = t;
  if (autoplay) start();
}
portrait.onchange = loadFilm;
reduce.onchange = () => { if (reduce.matches) video.pause(); };
video.onloadedmetadata = () => {
  slider.max = video.duration;
  get('#duration').textContent = clock(video.duration);
  update();
};
video.onplay = video.onpause = video.ontimeupdate = update;
play.onclick = () => video.paused ? start() : video.pause();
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
loadFilm();
