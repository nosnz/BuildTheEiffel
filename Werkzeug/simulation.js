// Balance des Eiffelturm-Spiels im Zeitraffer: node simulation.js [Stunden] [Klicks/s] [Neustart ab x min je Abschnitt] ['{"F":2.4}']
const [,, H = 6, KL = 5, G = 12, P = '{}'] = process.argv;
const B = Object.assign({ F: 2.3, u: .05, g: 1.15, c: [30, 40, 60, 90, 120], lohn: 10, pat: 1.4, patC: 800, patF: 14, min: 60, minK: 20 }, JSON.parse(P));
const TEILE = 18038, SEC = [.06, .17, .30, .42, .54, .65, .76, .87, .95, 1];
const neu = d => ({ geld: 0, lager: [0, 0, 0, 0], k: 0, t: 0, sec: 0, L: [0, 0, 0, 0, 0], hand: 0, pat: 0, lohnU: 0, alle: 1, st: [1, 1, 1, 1, 1], handK: 1, lohnK: 1, rab: 1, d: d || { med: 0, kraft: 0, gold: 0 } });
let S = neu(), t = 0, letzt = 0, zeile = [], n = 0;
const soll = () => TEILE * 1000 ** S.k, glob = () => B.pat ** S.pat * S.alle * 3 ** S.d.kraft;
const rate = i => { let r = B.u * S.L[i] * B.F ** Math.floor(S.L[i] / 10) * S.st[i] * glob(); if (i === 4) { const x = r * (B.min + B.minK * S.k) * 5 / soll(); if (x > 1) r *= x ** -.75; } return r; };
const klick = i => [.25, .25, .5, 1, 1][i] * 2 ** S.hand * S.handK + rate(i) * .25;
const cost = i => B.c[i] * B.g ** S.L[i] * S.rab;
function arbeite(i, m) { // m in Bauteil-Einheiten; Lager: Eisen, Nieten, Platten, Traeger, alle in Bauteil-Einheiten
  const cap = 40 + rate(4) * 30 + klick(3) * 4; const E = [0, .105, .30, .595]; // Eisenanteile
  if (i === 0) { S.lager[0] += Math.min(m, Math.max(0, cap * 2 - S.lager[0])); return; }
  if (i < 4) { m = Math.min(m, Math.max(0, cap - S.lager[i]), S.lager[0] / E[i]); S.lager[0] -= m * E[i]; S.lager[i] += m; return; }
  m = Math.min(m, S.lager[1], S.lager[2], S.lager[3], soll() - S.t); for (const j of [1, 2, 3]) S.lager[j] -= m; S.t += m; S.geld += m * B.lohn * 1.2 ** S.lohnU * S.lohnK * 2 ** S.d.gold;
}
const karte = () => { const r = Math.random() * 100; if (r < 24) S.alle *= 1.25; else if (r < 30) S.alle *= 1.5; else if (r < 52) S.st[Math.random() * 5 | 0] *= 2; else if (r < 66) S.handK *= 2; else if (r < 84) S.lohnK *= 1.25; else S.rab *= .85; };
while (t < H * 3600) {
  const dt = .5; t += dt; for (const i of [4, 3, 2, 1, 0]) arbeite(i, rate(i) * dt);
  const kl = S.k < 1 ? KL : KL / 5; for (let c = 0; c < kl * dt || Math.random() < (kl * dt) % 1 && c < 1; c++) { const l = S.lager; arbeite(l[3] >= 1 && l[2] >= 1 && l[1] >= 1 ? 4 : l[0] < .7 ? 0 : [1, 2, 3].reduce((a, b) => l[b] < l[a] ? b : a), klick(l[3] >= 1 && l[2] >= 1 && l[1] >= 1 ? 4 : l[0] < .7 ? 0 : [1, 2, 3].reduce((a, b) => l[b] < l[a] ? b : a))); }
  for (let z = 0; z < 40; z++) { // immer den Engpass ausbauen
    const i = [0, 1, 2, 3, 4].reduce((a, b) => B.u * S.L[b] * B.F ** Math.floor(S.L[b] / 10) * S.st[b] < B.u * S.L[a] * B.F ** Math.floor(S.L[a] / 10) * S.st[a] ? b : a); let ok = false;
    const pc = B.patC * B.patF ** S.pat, lc = 1500 * 15 ** S.lohnU, hc = 80 * 6 ** S.hand;
    if (S.geld * .6 > pc) { S.geld -= pc; S.pat++; ok = true; } if (S.geld * .5 > lc) { S.geld -= lc; S.lohnU++; ok = true; } if (S.geld * (S.k ? .1 : .4) > hc) { S.geld -= hc; S.hand++; ok = true; }
    if (S.geld >= cost(i)) { S.geld -= cost(i); S.L[i]++; ok = true; } if (!ok) break;
  }
  while (S.sec < 10 && S.t >= soll() * SEC[S.sec] * .999999) { S.sec++; karte(); }
  if (S.sec === 10) { zeile.push(((t - letzt) / 60).toFixed(1)); letzt = t; S.k++; S.t = 0; S.sec = 0; }
  if ((t - letzt) / 60 > G * 4 && S.k >= 3) { const m = Math.floor(5 * 1.6 ** (S.k - 3)); console.log(`Lauf ${++n} ${(t / 3600).toFixed(1)}h Turm ${S.k} +${m} | min je Turm ${zeile.join(' ')} | L ${S.L}`); const d = S.d; d.med += m; let ok; do { ok = 0; const a = 2 * 1.5 ** d.kraft | 0, b = 3 * 1.6 ** d.gold | 0; if (d.med >= a) { d.med -= a; d.kraft++; ok = 1; } if (d.med >= b) { d.med -= b; d.gold++; ok = 1; } } while (ok); S = neu(d); zeile = []; letzt = t; }
}
console.log(`Ende Turm ${S.k} (${(S.t / soll() * 100).toFixed(0)} %) | min je Turm ${zeile.slice(0,30).join(' ')} | L ${S.L} pat ${S.pat} hand ${S.hand}`);
