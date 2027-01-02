(() => {
  const card = document.querySelector('.update-card');
  if (!card) return;
  const choices = Array.from(card.querySelectorAll('input'));
  const action = card.querySelector('#update-action');
  const status = card.querySelector('#update-status');
  let installed = false;

  function render(restored = false) {
    const selected = choices.filter(box => box.checked).length;
    for (const box of choices) {
      const row = box.closest('.update-row');
      const done = installed && box.checked;
      box.disabled = installed;
      row.classList.toggle('is-picked', box.checked);
      row.classList.toggle('is-installed', done);
      const version = row.querySelector('.update-version');
      version.querySelector('span').toggleAttribute('hidden', done);
      version.querySelector('svg').toggleAttribute('hidden', done);
      if (done) {
        version.setAttribute('aria-label', '已更新至 ' + version.querySelector('b').textContent);
      } else {
        version.removeAttribute('aria-label');
      }
    }
    card.classList.toggle('finished', installed);
    action.disabled = !selected;
    action.textContent = installed ? '模拟回退' : '模拟更新' + (selected ? ' ' + selected + ' 项' : '');
    status.textContent = installed ? '已更新 ' + selected + ' 项，旧版已备份'
      : restored ? '已回退 ' + selected + ' 项，恢复原版'
      : selected ? '已选 ' + selected + ' 项，跳过本机改动' : '勾选想更新的技能';
  }

  for (const box of choices) {
    box.addEventListener('change', () => render());
  }
  action.addEventListener('click', () => {
    installed = !installed;
    render(!installed);
  });
  render();
  card.hidden = false;
})();
