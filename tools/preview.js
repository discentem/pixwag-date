// Renders docs/preview.svg: a mockup of the face drawn with the same layout and
// digit-cut maths as src/c/main.c. The date font is a stand-in for Pebble's
// Gothic Bold, so text position may differ by a pixel or two on a real watch.
//
// Run on macOS:  osascript -l JavaScript tools/preview.js > docs/preview.svg
function run(argv) {
  var themes = [
    { hour: '#ffffff', minute: '#aaaaaa', bg: '#000000' },
    { hour: '#aad4ff', minute: '#d4ffff', bg: '#555555' },
  ];
  // [name, width, height, round, hour, minute, weekday, date]
  var faces = [
    ['basalt', 144, 168, false, 10, 10, 'FRI', '27 NOV'],
    ['emery', 200, 228, false, 23, 45, 'SAT', '28 NOV'],
    ['chalk', 180, 180, true, 8, 57, 'SUN', '29 NOV'],
    ['gabbro', 260, 260, true, 16, 29, 'MON', '30 NOV'],
  ];
  var out = [], gap = 24, pad = 24;
  var totalW = pad * 2 + faces.reduce(function (a, f) { return a + f[1]; }, 0) + gap * (faces.length - 1);
  var rowH = 260, totalH = pad * 2 + themes.length * rowH + (themes.length - 1) * gap;

  function trunc(n) { return Math.trunc(n); }
  function px(len, p) { return trunc(len * p / 100); }
  function rect(x, y, w, h, c) {
    if (w > 0 && h > 0) out.push('<rect x="' + x + '" y="' + y + '" width="' + w + '" height="' + h + '" fill="' + c + '"/>');
  }
  function digit(ox, oy, r, d, fg, bg, t) {
    rect(ox + r[0], oy + r[1], r[2], r[3], fg);
    function clear(x0, y0, x1, y1) {
      var ax = r[0] + px(r[2], x0), ay = r[1] + px(r[3], y0), bx = r[0] + px(r[2], x1), by = r[1] + px(r[3], y1);
      rect(ox + ax, oy + ay, bx - ax, by - ay, bg);
    }
    function hs(y, x0, x1) {
      var ax = r[0] + px(r[2], x0), bx = r[0] + px(r[2], x1), cy = r[1] + px(r[3], y) - trunc(t / 2);
      rect(ox + ax, oy + cy, bx - ax, t, bg);
    }
    function vs(x, y0, y1) {
      var ay = r[1] + px(r[3], y0), by = r[1] + px(r[3], y1), cx = r[0] + px(r[2], x) - trunc(t / 2);
      rect(ox + cx, oy + ay, t, by - ay, bg);
    }
    switch (d) {
      case 0: vs(50, 22, 78); break;
      case 1: clear(0, 22, 30, 100); break;
      case 2: hs(33, 0, 62); hs(67, 38, 100); break;
      case 3: hs(33, 0, 62); hs(67, 0, 62); break;
      case 4: vs(50, 0, 45); clear(0, 62, 50, 100); break;
      case 5: hs(33, 38, 100); hs(67, 0, 62); break;
      case 6: hs(33, 38, 100); hs(67, 35, 65); break;
      case 7: clear(0, 28, 60, 100); break;
      case 8: hs(33, 35, 65); hs(67, 35, 65); break;
      case 9: hs(33, 35, 65); hs(67, 0, 62); break;
    }
  }

  themes.forEach(function (th, row) {
    var x = pad, rowY = pad + row * (rowH + gap);
    faces.forEach(function (f) {
      var W = f[1], H = f[2], round = f[3], ox = x, oy = rowY + trunc((rowH - H) / 2), id = 'c' + row + f[0];
      if (round) out.push('<clipPath id="' + id + '"><circle cx="' + (ox + W / 2) + '" cy="' + (oy + H / 2) + '" r="' + (W / 2) + '"/></clipPath><g clip-path="url(#' + id + ')">');
      else out.push('<clipPath id="' + id + '"><rect x="' + ox + '" y="' + oy + '" width="' + W + '" height="' + H + '" rx="4"/></clipPath><g clip-path="url(#' + id + ')">');
      rect(ox, oy, W, H, th.bg);
      // Same layout as canvas_update() in src/c/main.c
      var t = Math.max(2, trunc(W / 48)), big = W >= 200;
      var cw = trunc((W - t) / 2), ch = trunc((H - t) / 2), rx = cw + t, rw = W - rx, by = ch + t, bh = H - by;
      var cells = [[0, 0, cw, ch], [rx, 0, rw, ch], [0, by, cw, bh], [rx, by, rw, bh]];
      var h = f[4], m = f[5], dg = [trunc(h / 10), h % 10, trunc(m / 10), m % 10];
      var sh = big ? 26 : 20, mb = round ? trunc(H * 6 / 100) : 0, sy = bh - mb - sh;
      for (var i = 0; i < 4; i++) {
        digit(ox, oy, cells[i], dg[i], i < 2 ? th.hour : th.minute, th.bg, t);
        if (i >= 2) rect(ox + cells[i][0], oy + cells[i][1] + sy, cells[i][2], sh, th.minute);
      }
      var fs = big ? 21 : 15, base = oy + by + sy + Math.round(sh / 2) + Math.round(fs * 0.36);
      var font = 'font-family="Arial Narrow, Roboto Condensed, Helvetica, sans-serif" font-weight="bold" font-size="' + fs + '"';
      out.push('<text x="' + (ox + cw - 4) + '" y="' + base + '" text-anchor="end" ' + font + ' fill="' + th.bg + '">' + f[6] + '</text>');
      out.push('<text x="' + (ox + rx + 4) + '" y="' + base + '" ' + font + ' fill="' + th.bg + '">' + f[7] + '</text>');
      out.push('</g>');
      x += W + gap;
    });
  });
  return '<svg xmlns="http://www.w3.org/2000/svg" width="' + totalW + '" height="' + totalH + '" viewBox="0 0 ' + totalW + ' ' + totalH + '">' +
    '<rect width="100%" height="100%" rx="16" fill="#2b2b2b"/>' + out.join('') + '</svg>\n';
}
