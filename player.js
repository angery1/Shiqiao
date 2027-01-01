'use strict';
(() => {
  const dialog = document.getElementById('movie');
  const stage = dialog.querySelector('.stage');
  const film = dialog.querySelector('video');
  const play = document.getElementById('play');
  const problem = document.getElementById('problem');
  const chapters = [...dialog.querySelectorAll('[data-time]')];
  const trailer = document.querySelector('[data-movie]');
  const link = /^#(?:video|t=(\d+(?:\.\d+)?))$/;
  if (!dialog.showModal || !film.canPlayType('video/mp4')) return;

  let start = 0;
  let previous = '';
  let active = chapters.find(item => item.hasAttribute('aria-current'));
  function replaceHash(hash) {
    if (location.hash === hash) return;
    history.replaceState(history.state,'',location.pathname + location.search + hash);
  }
  function highlight(time) {
    const current = chapters.filter(a => Number(a.dataset.time) <= time).pop() || chapters[0];
    if (current === active) return;
    if (active) active.removeAttribute('aria-current');
    current.setAttribute('aria-current','true');
    active = current;
  }
  function showControls() {
    stage.classList.remove('waiting');
    play.hidden = true;
    film.controls = true;
    film.removeAttribute('tabindex');
  }
  function failed() {
    showControls();
    problem.hidden = false;
  }
  function seek(time,focus) {
    if (film.error) return failed();
    start = time;
    showControls();
    if (focus) film.focus({preventScroll:true});
    if (film.currentTime !== time) film.currentTime = time;
    film.play()?.catch(error => {
      if (error.name !== 'AbortError' && error.name !== 'NotAllowedError') failed();
    });
    highlight(time);
  }
  function poster(time) {
    start = time;
    film.controls = false;
    film.tabIndex = -1;
    stage.classList.add('waiting');
    play.hidden = false;
    const label = '00:' + String(Math.floor(start)).padStart(2,'0');
    play.querySelector('span').textContent = time ? '播放片段' : '播放演示';
    const clock = play.querySelector('time');
    clock.textContent = time ? label : '00:40';
    clock.dateTime = 'PT' + (time || 40) + 'S';
    play.setAttribute('aria-label', time ? '从 ' + label + ' 播放' : '播放 40 秒演示');
    highlight(time);
    play.focus({preventScroll:true});
  }
  function openMovie(time,autoplay) {
    if (!dialog.open) {
      dialog.showModal();
      dialog.scrollTop = 0;
    }
    if (film.error) return failed();
    if (autoplay) seek(time,true);
    else poster(time);
  }
  function route(event) {
    const match = link.exec(location.hash);
    if (!match) {
      if (dialog.open) dialog.close();
      return;
    }
    if (event && !dialog.open) {
      const old = new URL(event.oldURL).hash;
      previous = link.test(old) ? '' : old;
    }
    const time = Number(match[1]) || 0;
    openMovie(time < 40 ? time : 0,dialog.open && !film.paused);
  }

  const alternate = e => e.ctrlKey || e.metaKey || e.shiftKey || e.altKey || e.button !== 0;
  trailer.addEventListener('click', event => {
    if (alternate(event)) return;
    event.preventDefault();
    previous = link.test(location.hash) ? '' : location.hash;
    replaceHash('#video');
    openMovie(0,true);
  });
  stage.addEventListener('click', () => {
    if (stage.classList.contains('waiting')) seek(start,true);
  });
  for (const item of chapters) {
    item.addEventListener('click', event => {
      if (alternate(event)) return;
      event.preventDefault();
      const time = Number(item.dataset.time);
      replaceHash(time ? '#t='+time : '#video');
      seek(time,false);
    });
  }
  film.addEventListener('timeupdate', () => {
    if (dialog.open && !stage.classList.contains('waiting')) highlight(film.currentTime);
  });
  film.addEventListener('error',failed);
  film.querySelector('source').addEventListener('error',failed);
  film.addEventListener('play', showControls);
  dialog.addEventListener('close', () => {
    film.pause();
    // Cancel any pending transfer and free the media decoder when leaving.
    if (film.readyState || film.networkState === film.NETWORK_LOADING) film.load();
    stage.classList.remove('waiting');
    if (link.test(location.hash)) replaceHash(previous);
    previous = '';
    problem.hidden = true;
  });
  window.addEventListener('hashchange',route);
  route();
})();
