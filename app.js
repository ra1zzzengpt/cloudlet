const views = document.querySelector('.views');
const preview = document.querySelector('.preview');
const image = preview.querySelector('img');
const dialog = document.querySelector('dialog');
const enlarged = dialog.querySelector('img');

views.hidden = false;
for (const button of views.querySelectorAll('button')) {
  button.addEventListener('click', () => {
    views.querySelector('[aria-pressed="true"]').setAttribute('aria-pressed', 'false');
    button.setAttribute('aria-pressed', 'true');
    image.alt = button.dataset.alt;
    image.src = preview.href = `assets/${button.dataset.image}.png`;
  });
}

preview.addEventListener('click', event => {
  if (!dialog.showModal || event.ctrlKey || event.metaKey || event.shiftKey) return;
  event.preventDefault();
  enlarged.src = image.src;
  enlarged.alt = image.alt;
  dialog.showModal();
});

dialog.addEventListener('click', event => {
  if (event.target === dialog) dialog.close();
});
