// The comparison sliders, and the read-out on charts. The text works without it.
document.querySelectorAll('.compare input').forEach(i =>
  i.addEventListener('input', () => i.parentNode.style.setProperty('--at', i.value + '%')));

const tip = document.getElementById('tip');
document.querySelectorAll('svg[data-plot]').forEach(svg => {
  const d = JSON.parse(svg.dataset.plot), cross = svg.querySelector('.cross');
  const hide = () => { tip.hidden = true; cross.setAttribute('visibility', 'hidden'); };
  svg.addEventListener('pointerleave', hide);
  svg.addEventListener('pointermove', e => {
    const box = svg.getBoundingClientRect(), x = (e.clientX - box.left) * svg.viewBox.baseVal.width / box.width;
    let k = 0;
    d.px.forEach((p, i) => { if (Math.abs(p - x) < Math.abs(d.px[k] - x)) k = i; });
    cross.setAttribute('x1', d.px[k]); cross.setAttribute('x2', d.px[k]); cross.setAttribute('visibility', 'visible');
    tip.textContent = d.xname + ' ' + d.x[k] + '\n' + d.series.filter(s => s.v[k] !== null).map(s => s.name + '  ' + s.v[k]).join('\n');
    tip.hidden = false;
    tip.style.left = Math.min(e.pageX + 14, document.documentElement.clientWidth - tip.offsetWidth - 8) + 'px';
    tip.style.top = e.pageY + 14 + 'px';
  });
});
