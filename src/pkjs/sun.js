// Berekent zonsopgang en -ondergang op de telefoon (NOAA-benadering).
var FALLBACK = { lat: 52.37, lon: 4.90 }; // Amsterdam

function sunTimes(date, lat, lon) {
  var rad = Math.PI / 180;
  var start = Date.UTC(date.getFullYear(), 0, 1);
  var today = Date.UTC(date.getFullYear(), date.getMonth(), date.getDate());
  var day = Math.round((today - start) / 86400000) + 1;
  var g = 2 * Math.PI / 365 * (day - 1);
  var eqtime = 229.18 * (0.000075 + 0.001868 * Math.cos(g) - 0.032077 * Math.sin(g)
      - 0.014615 * Math.cos(2 * g) - 0.040849 * Math.sin(2 * g));
  var decl = 0.006918 - 0.399912 * Math.cos(g) + 0.070257 * Math.sin(g)
      - 0.006758 * Math.cos(2 * g) + 0.000907 * Math.sin(2 * g)
      - 0.002697 * Math.cos(3 * g) + 0.00148 * Math.sin(3 * g);
  var cosH = Math.cos(90.833 * rad) / (Math.cos(lat * rad) * Math.cos(decl))
      - Math.tan(lat * rad) * Math.tan(decl);
  if (cosH < -1 || cosH > 1) return null; // pooldag of poolnacht
  var h = Math.acos(cosH) / rad;
  // tijdzone op het middaguur, zodat zomertijd klopt
  var offset = -new Date(date.getFullYear(), date.getMonth(), date.getDate(), 12).getTimezoneOffset();
  function local(utcMinutes) {
    return ((Math.round(utcMinutes + offset) % 1440) + 1440) % 1440;
  }
  return {
    rise: local(720 - 4 * (lon + h) - eqtime),
    set: local(720 - 4 * (lon - h) - eqtime)
  };
}

// Sends the times; if the watch does not take them, tries again a few times.
function deliver(message, tries) {
  Pebble.sendAppMessage(message, function () {
    console.log('Zonstijden aangekomen: ' + message.SUNRISE + ' ' + message.SUNSET);
  }, function () {
    console.log('Zonstijden niet aangekomen, nog ' + tries + ' keer');
    if (tries > 0) {
      setTimeout(function () { deliver(message, tries - 1); }, 3000);
    }
  });
}

function send(pos) {
  var times;
  try {
    times = sunTimes(new Date(), pos.lat, pos.lon);
  } catch (e) {
    console.log('Zonstijden berekenen mislukt: ' + e);
  }
  if (!times) {
    console.log('Geen zonsopgang of -ondergang op deze plek en dag');
    return;
  }
  deliver({ SUNRISE: times.rise, SUNSET: times.set }, 5);
}

function lastPosition() {
  try {
    return JSON.parse(localStorage.getItem('pos')) || FALLBACK;
  } catch (e) {
    return FALLBACK;
  }
}

function update() {
  if (!navigator.geolocation) {
    send(lastPosition());
    return;
  }
  navigator.geolocation.getCurrentPosition(
    function (p) {
      var pos = { lat: p.coords.latitude, lon: p.coords.longitude };
      localStorage.setItem('pos', JSON.stringify(pos));
      send(pos);
    },
    function () { send(lastPosition()); },
    { timeout: 15000, maximumAge: 3600000 }
  );
}

module.exports = update;
