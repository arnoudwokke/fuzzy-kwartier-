// Sends the sun times, and shows the settings page.
var sun = require('./sun');
var page = require('./page');

function stored() {
  try {
    return JSON.parse(localStorage.getItem('choice')) || {};
  } catch (e) {
    return {};
  }
}

Pebble.addEventListener('ready', sun);
Pebble.addEventListener('appmessage', sun);

Pebble.addEventListener('showConfiguration', function () {
  Pebble.openURL('data:text/html;charset=utf-8,' + encodeURIComponent(page(stored())));
});

Pebble.addEventListener('webviewclosed', function (e) {
  if (!e || !e.response) {
    return;
  }
  var choice;
  try {
    choice = JSON.parse(decodeURIComponent(e.response));
  } catch (err) {
    return;
  }
  localStorage.setItem('choice', JSON.stringify(choice));
  var target = Number(String(choice.date || '').replace(/-/g, '')) || 0;
  Pebble.sendAppMessage({QUARTERS: choice.quarters ? 1 : 0, TARGET: target}, function () {},
    function () {
      console.log('Instelling niet verstuurd');
    });
});
