'use strict';
(() => {
  const stage = document.querySelector('.stage');
  const film = stage.querySelector('video');
  const button = document.querySelector('#play');
  const alert = document.querySelector('#problem');
  const chapters = [...document.querySelectorAll('.chapters a')];

  if (!film.canPlayType('video/mp4')) return;
  function requestedTime() {
    const cue = location.hash.match(/^#t=(\d+(?:\.\d+)?)$/);
    return cue && Number(cue[1]) < 40 ? Number(cue[1]) : 0;
  }
  let start = requestedTime();
  let active = null;
  function highlight(seconds) {
    const current = chapters.filter(item => Number(item.dataset.time) <= seconds).pop() || chapters[0];
    if (current === active) return;
    for (const item of chapters) item.removeAttribute('aria-current');
    current.setAttribute('aria-current', 'true');
    active = current;
  }
  function nativeControls() {
    stage.classList.remove('waiting');
    button.hidden = true;
    film.controls = true;
    film.removeAttribute('tabindex');
  }
  function failed() {
    nativeControls();
    alert.hidden = false;
  }
  function playFrom(seconds, focusFilm) {
    if (film.error) return failed();
    nativeControls();
    if (focusFilm) film.focus({ preventScroll: true });
    if (seconds !== film.currentTime) film.currentTime = seconds;
    const playing = film.play();
    if (playing) playing.catch(err => {
      if (err.name !== 'AbortError' && err.name !== 'NotAllowedError') failed();
    });
    highlight(seconds);
  }
  film.addEventListener('error', failed);
  film.querySelector('source').addEventListener('error', failed);
  if (film.error) return failed();
  button.hidden = false;
  film.controls = false;
  film.tabIndex = -1;
  stage.classList.add('waiting');
  function updateStart() {
    const label = '00:' + String(Math.floor(start)).padStart(2, '0');
    button.querySelector('span').textContent = start ? '播放片段' : '播放演示';
    const time = button.querySelector('time');
    time.textContent = start ? label : '00:40';
    time.dateTime = 'PT' + (start || 40) + 'S';
    button.setAttribute('aria-label', start ? '从 ' + label + ' 播放' : '播放 40 秒演示');
    highlight(start);
  }
  updateStart();
  window.addEventListener('hashchange', () => {
    // A second chapter link may navigate within this document without reloading it.
    start = requestedTime();
    updateStart();
    if (!stage.classList.contains('waiting') && !film.error) film.currentTime = start;
  });
  stage.addEventListener('click', () => {
    if (stage.classList.contains('waiting')) playFrom(start, true);
  });
  for (const item of chapters) {
    item.addEventListener('click', event => {
      if (event.metaKey || event.ctrlKey || event.altKey || event.shiftKey || event.button !== 0) return;
      event.preventDefault();
      const seconds = Number(item.dataset.time);
      playFrom(seconds, false);
      const anchor = seconds ? '#t=' + seconds : '';
      history.replaceState(null, '', location.pathname + location.search + anchor);
      const box = stage.getBoundingClientRect();
      if (box.top < 0 || box.bottom > window.innerHeight) stage.scrollIntoView({block:'nearest'});
    });
  }
  film.addEventListener('play', nativeControls);
  film.addEventListener('timeupdate', () => {
    if (!stage.classList.contains('waiting')) highlight(film.currentTime);
  });
})();
