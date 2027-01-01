'use strict';
(() => {
  const $ = selector => document.querySelector(selector);
  const all = selector => [...document.querySelectorAll(selector)];
  document.addEventListener('click', event => {
    if (event.target.closest('a[href^="#"]')) document.documentElement.classList.add('smooth');
  });
  const header = $('#bar');
  const menu = $('.menu');
  const links = $('#links');
  function expand(open) {
    header.classList.toggle('expanded', open);
    menu.setAttribute('aria-expanded', String(open));
    menu.setAttribute('aria-label', open ? '关闭导航' : '打开导航');
  }
  const checkBar = () => header.classList.toggle('fixed', window.scrollY > 8);
  checkBar();
  window.addEventListener('scroll', checkBar, {passive:true});
  window.addEventListener('resize', () => { if (!menu.offsetWidth) expand(false) });
  menu.addEventListener('click', () => expand(!header.classList.contains('expanded')));
  document.addEventListener('click', event => {
    if (!menu.contains(event.target)) expand(false);
  });
  header.addEventListener('focusout', event => {
    if (event.relatedTarget && !header.contains(event.relatedTarget)) expand(false);
  });
  menu.addEventListener('keydown', event => {
    if (event.key === 'Tab' && !event.shiftKey && header.classList.contains('expanded')) {
      event.preventDefault();
      links.querySelector('a').focus();
    }
  });
  links.addEventListener('keydown',event => {
    if (event.key === 'Tab' && !event.shiftKey && event.target === links.lastElementChild && menu.offsetWidth) {
      event.preventDefault();
      expand(false);
      $('.edition').focus();
    }
  });
  document.addEventListener('keydown', event => {
    if (event.key !== 'Escape' || !header.classList.contains('expanded')) return;
    expand(false);
    menu.focus();
  });
  // Movement is driven only by the pointer. No permanent frame loop.
  const sculpture = $('.sculpt');
  const hero = $('.hero');
  const motion = matchMedia('(prefers-reduced-motion: no-preference) and (hover: hover) and (pointer: fine)');
  let frame;
  function move(x,y) {
    cancelAnimationFrame(frame);
    frame = requestAnimationFrame(() => {
      sculpture.style.setProperty('--px',x);
      sculpture.style.setProperty('--py',y);
    });
  }
  function point(event) {
    if (!motion.matches || event.pointerType === 'touch') return;
    const rect = hero.getBoundingClientRect();
    move(((event.clientX-rect.left)/rect.width-.5)*2, ((event.clientY-rect.top)/rect.height-.5)*2);
  }
  hero.addEventListener('pointermove',point,{passive:true});
  hero.addEventListener('pointerleave', () => move(0,0));
  motion.addEventListener?.('change', () => move(0,0));

  const gallery = $('#gallery');
  const largeShot = $('.zoomed img');
  const shot = $('.shot');
  const zoom = $('#zoom');
  const canvas = $('.zoomed');
  const hint = $('.zoom-hint');
  function resetZoom() {
    zoom.setAttribute('aria-label','放大实机界面');
    zoom.setAttribute('aria-pressed','false');
    hint.textContent = '点按图片放大';
    canvas.scrollTo(0,0);
  }
  zoom.addEventListener('click',event=>{
    if (zoom.getAttribute('aria-pressed') === 'true') return resetZoom();
    const r = zoom.getBoundingClientRect();
    const x = event.detail === 0 ? .5 : (event.clientX-r.left)/r.width;
    const y = event.detail === 0 ? .5 : (event.clientY-r.top)/r.height;
    zoom.setAttribute('aria-label','还原实机界面大小');
    zoom.setAttribute('aria-pressed','true');
    hint.textContent = '滑动查看细节，再次点按缩小';
    canvas.scrollTo(x*zoom.offsetWidth-canvas.clientWidth/2,y*zoom.offsetHeight-canvas.clientHeight/2);
  });
  canvas.addEventListener('keydown',event=>{
    if (zoom.getAttribute('aria-pressed') !== 'true' || !['ArrowLeft','ArrowRight','ArrowUp','ArrowDown'].includes(event.key)) return;
    event.preventDefault();
    event.stopPropagation();
    canvas.scrollBy(({ArrowLeft:-65,ArrowRight:65})[event.key] || 0,({ArrowUp:-65,ArrowDown:65})[event.key] || 0);
  });
  gallery.addEventListener('close',resetZoom);
  function changeTheme(theme) {
    shot.dataset.show = theme;
    const src = 'media/' + theme + '.webp';
    const alt = '拾巧' + (theme === 'light' ? '浅色' : '深色') + '实机界面，展示技能来源、中文说明与收藏';
    for (const img of [shot.querySelector('img'),largeShot]) {
      if (img.getAttribute('src') !== src) img.src = src;
      img.alt = alt;
    }
    for (const el of all('[data-theme]')) el.setAttribute('aria-pressed',String(el.dataset.theme === theme));
  }
  all('[data-theme]').forEach(el => el.addEventListener('click', () => changeTheme(el.dataset.theme)));
  all('[data-show]').forEach(el => el.addEventListener('click', () => {
    changeTheme(el.dataset.show);
    if (!gallery.showModal) return location.assign(largeShot.src);
    gallery.showModal();
    gallery.querySelector('.close').focus({preventScroll:true});
  }));
  for (const dialog of all('dialog')) {
    dialog.querySelector('.close').addEventListener('click', () => dialog.close());
    dialog.addEventListener('click', event => {
      if (event.target !== dialog) return;
      const b = dialog.getBoundingClientRect();
      if (event.clientX < b.left || event.clientX > b.right || event.clientY < b.top || event.clientY > b.bottom) dialog.close();
    });
  }
  document.addEventListener('keydown',event => {
    if (!gallery.open || !['ArrowLeft','ArrowRight'].includes(event.key)) return;
    event.preventDefault();
    changeTheme(shot.dataset.show === 'light' ? 'dark' : 'light');
  });
})();


// All actions below operate on the public examples only. Nothing persists after a reload.
(() => {
  const $ = sel => document.querySelector(sel);
  const all = sel => [...document.querySelectorAll(sel)];
  const trial = $('.trial');
  if (typeof examples === 'undefined') {
    const notice = document.createElement('p');
    notice.textContent = '示例数据暂时未加载，请刷新后再试。';
    trial.after(notice);
    return;
  }
  const apps = ['Codex','Antigravity','Claude Code'];
  const logos = ['codex','ag','claude'];
  const groups = {
    '思考与规划':['flag','#ac82ff','#7745df'],
    '开发与调试':['code','#56b9ff','#1167e4'],
    '写作与笔记':['pen','#ffbe50','#ff7426'],
    '设计与演示':['slides','#ff85b1','#e83977'],
    '研究与数据':['flask','#43daba','#0b9d8f'],
    '工具与自动化':['bolt','#96a6c1','#546884']
  };
  const format = { 'workshop-fox':'book', 'image-eraser':'image', 'quick-chart':'chart', 'brew':'chart',
    'lab-reader':'file', 'note-list':'file', 'pdf-draft':'file', 'slides-kit':'slides', 'svg-kit':'image' };
  const filters = {all:'全部技能', stars:'我的收藏'};
  const search = $('#search'), compact = $('#compact'), list = $('#rows');
  const inspector = $('.inspector'), detail = $('#detail'), star = $('#star');
  const original = $('#original'), copy = $('#copy'), msg = $('#msg');
  const last = examples[examples.length-1];
  const skills = examples.slice(0,-1);
  const first = skills.find(s=>s.id==='workshop-fox');
  if (first) skills.unshift(...skills.splice(skills.indexOf(first),1));
  const bookmarks = new Set();
  let added = false, filter = 'all', results = [], selected = null, english = false;
  const el = (tag,cl='',value='') => {
    const node = document.createElement(tag);
    if (cl) node.className = cl;
    if (value) node.textContent = value;
    return node;
  };
  const icon = name => {
    const svg = document.createElementNS('http://www.w3.org/2000/svg','svg');
    const use = document.createElementNS(svg.namespaceURI,'use');
    svg.setAttribute('class','ic');
    svg.setAttribute('aria-hidden','true');
    use.setAttribute('href','#i-'+name);
    svg.append(use);
    return svg;
  };
  function badge(skill) {
    const [symbol,tone,deep] = groups[skill.group];
    const box = el('span','badge');
    box.style.setProperty('--tone',tone);
    box.style.setProperty('--deep',deep);
    box.append(icon(format[skill.id] || symbol));
    return box;
  }
  function pressed(button,enabled) { button.setAttribute('aria-pressed', String(enabled)) }
  function matches(skill,f) {
    return f === 'all' || (f === 'stars' ? bookmarks.has(skill) : String(skill.app) === f || skill.group === f);
  }
  function setView(f,query) {
    filter = f;
    search.value = query;
    refresh();
  }
  const reset = () => setView('all','');
  for (const [key,style] of Object.entries(groups)) {
    const button = el('button');
    button.dataset.filter = key;
    const dot = el('i');
    dot.style.setProperty('--tone',style[1]);
    button.append(dot,el('span','',key));
    $('.groups').append(button);
  }
  const buttons = all('[data-filter]');
  for (const button of buttons) {
    const f = button.dataset.filter;
    const name = filters[f] || apps[f] || f;
    compact.add(new Option(name, f));
    button.addEventListener('click',() => setView(f,''));
  }
  compact.addEventListener('change', () => setView(compact.value,''));
  for (const cap of all('[data-app]')) {
    cap.addEventListener('click', event => {
      if (event.metaKey || event.ctrlKey || event.shiftKey || event.altKey) return;
      setView(cap.dataset.app,'');
    });
  }
  const queries = all('[data-query]');
  for (const button of queries) button.addEventListener('click',() => setView('all',button.dataset.query));
  $('#clear').addEventListener('click', () => {
    setView(filter,'');
    search.focus({preventScroll:true});
  });
  $('#reset').addEventListener('click',reset);
  $('.nothing button').addEventListener('click',() => {
    reset();
    search.focus({preventScroll:true});
  });
  function mark() {
    const active = bookmarks.has(selected);
    pressed(star,active);
    star.setAttribute('aria-label',active ? '取消收藏此技能' : '收藏此技能');
    $('[data-filter="stars"] small').textContent = bookmarks.size;
    compact.options[1].textContent = '我的收藏 · '+bookmarks.size;
  }
  function showDetail() {
    inspector.classList.toggle('empty', !selected);
    msg.textContent = '';
    $('#copyFallback').hidden = true;
    if (!selected) {
      detail.replaceChildren(icon('search'),el('span','','换个关键词试试'));
      return;
    }
    mark();
    const heading = el('div','item'), text = el('div');
    text.append(el('h3','',selected.title),el('code','',selected.command));
    heading.append(badge(selected),text);
    detail.replaceChildren(heading,el('p','',english ? selected.original : selected.summary));
    detail.lastChild.lang = english ? 'en' : 'zh-CN';
    $('.lang').replaceChildren(icon('globe'),english ? '英文原文' : '中文显示');
    pressed(original,english);
    original.querySelector('span').textContent = english ? '返回中文' : '查看原文';
    copy.querySelector('span').textContent = selected.app === 1 ? '复制名称' : '复制指令';
    const row = (key,value,logo) => {
      const box = el('div'), dd = el('dd');
      if (logo) dd.append(icon(logo));
      dd.append(value);
      box.append(el('dt','',key),dd);
      return box;
    };
    $('#info').replaceChildren(
      row('所属应用',apps[selected.app],logos[selected.app]),
      row('技能来源',selected === last ? '个人技能 · 2 个位置' : '个人技能'),
      row('用途分类',selected.group)
    );
    if (selected === last) {
      const switchCopy = el('button','sources');
      const locations = ['个人目录','项目目录'];
      let source = 0;
      function updateSource() {
        switchCopy.replaceChildren(locations[source]+' · '+(source+1)+'/2',icon('refresh'));
        switchCopy.setAttribute('aria-label','当前来源为'+locations[source]+'，切换到'+locations[1-source]);
        msg.textContent = '发现 2 份相同副本，合并为 1 条。可切换来源。';
      }
      switchCopy.addEventListener('click',()=>{ source = 1-source; updateSource() });
      updateSource();
      $('#info div:nth-child(2) dd').replaceChildren(switchCopy);
    }
  }
  function choose(index,focus=false,scroll=false) {
    if (!results[index]) return;
    selected = results[index];
    english = false;
    [...list.children].forEach((row,i) => {
      pressed(row, i === index);
      row.tabIndex = i === index ? 0 : -1;
    });
    const row = list.children[index];
    if (focus) row.focus({preventScroll:true});
    if (scroll) {
      const r = row.getBoundingClientRect(), l = list.getBoundingClientRect();
      if (r.top < l.top) list.scrollTop += r.top - l.top - 3;
      if (r.bottom > l.bottom) list.scrollTop += r.bottom - l.bottom + 3;
    }
    showDetail();
  }
  function refresh() {
    const available = added ? [last,...skills] : skills;
    const value = search.value.trim().toLowerCase();
    const terms = value.split(/\s+/);
    results = available.filter(s => {
      if (!matches(s,filter)) return false;
      const text = [s.title,s.id,s.summary,s.original,s.command,s.group,apps[s.app]].join(' ').toLowerCase();
      return terms.every(q=>text.includes(q));
    });
    compact.value = filter;
    for (const [i,button] of buttons.entries()) {
      const f = button.dataset.filter;
      pressed(button,filter === f);
      const count = available.filter(skill=>matches(skill,f)).length;
      const small = button.querySelector('small');
      if (small) small.textContent = count;
      compact.options[i].textContent = (filters[f] || apps[f] || f) + ' · ' + count;
    }
    for (const button of queries) pressed(button,filter==='all' && value===button.dataset.query.toLowerCase());
    $('#clear').hidden = !search.value;
    const emptyStars = filter === 'stars' && !bookmarks.size;
    $('#hits').textContent = (value ? '搜索结果' : filters[filter] || apps[filter] || filter)+' · '+results.length;
    list.hidden = !results.length;
    $('.nothing').hidden = !!results.length;
    $('.nothing b').textContent = emptyStars ? '还没有收藏' : '没有匹配的示例';
    $('.nothing span').textContent = emptyStars ? '点技能详情中的星标，试着收藏一条。' : '试试更短的关键词，或查看全部示例。';
    list.replaceChildren(...results.map((skill,index)=>{
      const row = el('button','row');
      const labels = el('span','labels');
      const alias = el('small');
      alias.append(icon(logos[skill.app]),el('span','',skill.id));
      labels.append(el('b','',skill.title),alias);
      row.append(badge(skill),labels);
      if (skill === last) row.append(el('span','tag','新增'));
      row.setAttribute('aria-label',[skill.title,apps[skill.app],skill.id].join(' '));
      row.addEventListener('click',()=>choose(index));
      return row;
    }));
    list.scrollTop = 0;
    if (results.length) choose(0);
    else { selected = null; showDetail() }
  }
  search.addEventListener('input',refresh);
  search.addEventListener('focus',()=>search.select());
  search.addEventListener('keydown', event=>{
    if (event.isComposing) return;
    if (event.key==='Escape' && search.value) {
      event.preventDefault();
      setView(filter,'');
    }
    if (event.key==='Enter' && selected) {
      event.preventDefault();
      copy.click();
    }
  });
  function moveSelection(event) {
    if (!selected || event.isComposing || !['ArrowDown','ArrowUp'].includes(event.key)) return;
    event.preventDefault();
    const index = results.indexOf(selected);
    const change = event.key === 'ArrowUp' ? -1 : 1;
    choose(Math.max(0,Math.min(results.length-1,index+change)),event.currentTarget === list,true);
  }
  search.addEventListener('keydown',moveSelection);
  list.addEventListener('keydown',moveSelection);
  document.addEventListener('keydown',event=>{
    if (event.isComposing || event.altKey || event.shiftKey || !event.ctrlKey && !event.metaKey ||
        event.key.toLowerCase()!=='k' || $('dialog[open]')) return;
    event.preventDefault();
    if ($('#bar').classList.contains('expanded')) $('.menu').click();
    $('.prompts').scrollIntoView({block:'start'});
    search.focus({preventScroll:true});
    search.select();
  });
  original.addEventListener('click',()=>{ english = !english; showDetail() });
  star.addEventListener('click',()=>{
    if (!selected) return;
    if (bookmarks.has(selected)) bookmarks.delete(selected);
    else bookmarks.add(selected);
    mark();
    if (filter === 'stars') {
      refresh();
      if (!selected) $('.nothing button').focus({preventScroll:true});
    } else msg.textContent = bookmarks.has(selected) ? '已收藏，刷新网页后会清空。' : '已取消收藏。';
  });
  copy.addEventListener('click',async()=>{
    const skill = selected;
    if (!skill) return;
    $('#copyFallback').hidden = true;
    try {
      await navigator.clipboard.writeText(skill.command);
      if (selected === skill) msg.textContent = '已复制 '+skill.command+'（示例）';
    } catch {
      if (selected !== skill) return;
      $('#copyFallback').hidden = false;
      const fallback = $('#fallback');
      fallback.value = skill.command;
      fallback.select();
      msg.textContent = '浏览器没有允许直接复制。';
    }
  });
  $('#simulate').addEventListener('click',event=>{
    added = !added;
    pressed(event.currentTarget,added);
    $('#simulate span').textContent = added ? '还原示例' : '模拟发现新技能';
    if (!added) bookmarks.delete(last);
    reset();
  });
  refresh();
  trial.hidden = false;
})();
