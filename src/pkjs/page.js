// The settings page. `chosen` is what was saved last: {quarters, date}.
module.exports = function (chosen) {
  var date = /^\d{4}-\d\d-\d\d$/.test(chosen.date) ? chosen.date : '';
  function radio(value, title, text) {
    return '<label><input type="radio" name="q" value="' + value + '"' +
      (!!chosen.quarters === !!value ? ' checked' : '') + '><span><b>' + title + '</b><br>' +
      text + '</span></label>';
  }
  return '<!DOCTYPE html><html><head><meta charset="utf-8">' +
    '<meta name="viewport" content="width=device-width, initial-scale=1">' +
    '<title>Arnouds Fuzzy Time</title><style>' +
    'body{background:#111;color:#eee;font:16px sans-serif;margin:16px}' +
    'label{display:block;margin:8px 0}label span{display:block;border:2px solid #444;' +
    'border-radius:10px;padding:12px}input[type=radio]{display:none}' +
    'input:checked+span{border-color:#fa0;background:#2a2000}' +
    'input[type=date],button{width:100%;box-sizing:border-box;font:inherit;padding:12px;' +
    'border-radius:10px;border:2px solid #444;background:#222;color:#eee;margin:6px 0}' +
    '#save{background:#fa0;color:#111;border:0;font-weight:bold;margin-top:20px}' +
    '</style></head><body><h2>Hoe fuzzy?</h2>' +
    radio(0, 'Per vijf minuten', 'vijf over drie, tien over drie') +
    radio(1, 'Per kwartier', 'drie uur, kwart over drie') +
    '<h2>Aftellen naar</h2><input type="date" id="date" value="' + date + '">' +
    '<button type="button" id="clear">Niet aftellen</button>' +
    '<button type="button" id="save">Opslaan</button><script>' +
    'document.getElementById("clear").onclick=function(){' +
    'document.getElementById("date").value=""};' +
    'document.getElementById("save").onclick=function(){' +
    'var c={quarters:Number(document.querySelector("input[name=q]:checked").value),' +
    'date:document.getElementById("date").value};' +
    'location.href="pebblejs://close#"+encodeURIComponent(JSON.stringify(c))};' +
    '</script></body></html>';
};
