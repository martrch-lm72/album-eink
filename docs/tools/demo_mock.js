// A pretend frame for the online demo: answers the album page's requests inside this tab.
// Nothing is sent anywhere; reloading the page restores the four demo photos.
(() => {
  const DEMO = ['balloons', 'guitar', 'oysters', 'winter'];
  const first = new URLSearchParams(location.search).has('first');
  const st = { interval: 10, night: false, from: 22, to: 7, lang: null, setup: !first, time: 0 };
  let photos = DEMO.map(n => ({ name: n + '.bmp', w: 800, h: 480, size: 1152054 }));
  let current = photos[2].name;
  const files = new Map(), thumbs = new Map();   // name -> Blob, for photos added during the visit
  const realFetch = window.fetch.bind(window);
  const json = (o, status = 200) => new Response(JSON.stringify(o), { status, headers: { 'content-type': 'application/json' } });
  const text = (s, status = 200) => new Response(s, { status, headers: { 'content-type': 'text/plain' } });
  const settings = () => {
    const o = { interval: st.interval, night: st.night, from: st.from, to: st.to, setup: st.setup,
                time: st.time ? Math.floor(Date.now() / 1000) : 0, timeOk: !!st.time };
    if (st.lang) o.lang = st.lang;   // until someone chooses, the page follows the browser's language
    return o;
  };
  const pause = ms => new Promise(r => setTimeout(r, ms));

  async function handle(url, method, body) {
    const u = new URL(url, location.href), q = u.searchParams, path = u.pathname.replace(/^.*?(\/(api|photos|thumbs)\/)/, '$1');
    const name = q.get('name');
    if (path === '/api/list') return json({ photos, free: 14 * 2 ** 30, total: 15 * 2 ** 30, current });
    if (path === '/api/settings') {
      if (method === 'POST') {
        const iv = q.has('interval') ? +q.get('interval') : st.interval, lang = q.get('lang') || st.lang;
        if (![10, 30, 60, 180, 1440].includes(iv) || (lang && !['fr', 'en'].includes(lang))) return text('réglage refusé', 400);
        st.interval = iv; st.lang = lang;
        if (q.has('night')) st.night = q.get('night') === '1';
        if (q.has('from')) st.from = +q.get('from');
        if (q.has('to')) st.to = +q.get('to');
        if (q.has('setup')) st.setup = q.get('setup') === '1';
      }
      return json(settings());
    }
    if (path === '/api/time') { st.time = 1; return text('ok'); }
    if (path === '/api/upload') {
      const blob = new Blob([body]);
      let w = 800, h = 480;
      try { const v = new DataView(await blob.slice(0, 26).arrayBuffer()); w = v.getInt32(18, true); h = Math.abs(v.getInt32(22, true)); } catch (e) {}
      files.set(name, blob); thumbs.delete(name);
      photos = photos.filter(p => p.name !== name).concat({ name, w, h, size: blob.size });
      return text('ok');
    }
    if (path === '/api/thumb') { thumbs.set(name, new Blob([body], { type: 'image/jpeg' })); return text('ok'); }
    if (path === '/api/delete') {
      photos = photos.filter(p => p.name !== name); files.delete(name); thumbs.delete(name);
      if (current === name) current = photos[0]?.name || '';
      return text('ok');
    }
    if (path === '/api/shuffle') {
      for (let i = photos.length - 1; i > 0; i--) { const j = Math.floor(Math.random() * (i + 1)); [photos[i], photos[j]] = [photos[j], photos[i]]; }
      return text('ok');
    }
    if (path === '/api/exit') return text('ok');
    const m = path.match(/^\/(photos|thumbs)\/(.+)$/);
    if (m) {
      const n = decodeURIComponent(m[2]).replace(/\.jpg$/, m[1] === 'thumbs' ? '' : '.jpg');
      const mine = (m[1] === 'thumbs' ? thumbs : files).get(n);
      if (mine) return new Response(mine);
      const demo = DEMO.find(d => d + '.bmp' === n);
      return demo ? realFetch('../img/' + demo + '.png') : text('absent', 404);
    }
    return text('inconnu', 404);
  }
  const ours = url => /\/(api|photos|thumbs)\//.test(new URL(url, location.href).pathname);

  window.fetch = (input, opts = {}) => {
    const url = typeof input === 'string' ? input : input.url;
    if (!ours(url)) return realFetch(input, opts);
    return pause(120).then(() => handle(url, (opts.method || 'GET').toUpperCase(), opts.body));
  };
  // Uploads go through XMLHttpRequest for their progress bar: play a short pretend transfer.
  const RealXHR = window.XMLHttpRequest;
  window.XMLHttpRequest = function () {
    const real = new RealXHR(), fake = { upload: {}, status: 0, responseText: '' };
    let url = '', method = 'GET', mine = false;
    fake.open = (m, u, ...rest) => { method = m; url = u; mine = ours(u); if (!mine) real.open(m, u, ...rest); };
    fake.send = async body => {
      if (!mine) { real.onload = () => { fake.status = real.status; fake.responseText = real.responseText; fake.onload?.(); }; real.onerror = () => fake.onerror?.(); return real.send(body); }
      const total = body?.size || body?.byteLength || 1;
      for (let i = 1; i <= 10; i++) { await pause(110); fake.upload.onprogress?.({ lengthComputable: true, loaded: total * i / 10, total }); }
      const r = await handle(url, method.toUpperCase(), body);
      fake.status = r.status; fake.responseText = await r.text(); fake.onload?.();
    };
    return fake;
  };

  addEventListener('DOMContentLoaded', () => {
    const bar = document.createElement('div');
    bar.setAttribute('lang', '');
    bar.style.cssText = 'background:#1c1c1e;color:#f1f2ef;font:600 14px/1.4 system-ui,sans-serif;padding:8px 16px;display:flex;flex-wrap:wrap;gap:4px 18px;justify-content:center;text-align:center';
    bar.innerHTML = '<span>Démo : un faux cadre dans cet onglet, rien n\'est envoyé. · Demo: a pretend frame in this tab, nothing is sent.</span>'
      + '<a href="../" style="color:#e8d228">← Album E-Ink</a>';
    document.body.prepend(bar);
  });
})();
