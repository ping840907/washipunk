var Clay = require('pebble-clay');
var clayConfig = require('./config.json');
var customClay = require('./custom-clay');
var clay = new Clay(clayConfig, customClay, { autoHandleEvents: false });

Pebble.addEventListener('showConfiguration', function() {
  var saved = {};
  try {
    saved = JSON.parse(localStorage.getItem('clay-settings')) || {};
  } catch (e) {
    console.log('Failed to read clay-settings: ' + e);
  }
  clay.meta.userData = { hasSavedLang: !!saved.UI_LANG };
  Pebble.openURL(clay.generateUrl());
});

Pebble.addEventListener('webviewclosed', function(e) {
  if (!e || !e.response) {
    return;
  }
  var dict = clay.getSettings(e.response, false);
  delete dict.UI_LANG;
  if (Object.prototype.hasOwnProperty.call(dict, 'KEY_WEEKDAY_STYLE')) {
    var wsRaw = dict.KEY_WEEKDAY_STYLE;
    var wsVal = (typeof wsRaw === 'object' && wsRaw) ? wsRaw.value : wsRaw;
    var wsNum = parseInt(wsVal, 10);
    dict.KEY_WEEKDAY_STYLE = { value: isNaN(wsNum) ? 0 : wsNum };
  }
  Pebble.sendAppMessage(Clay.prepareSettingsForAppMessage(dict), function() {
    console.log('Sent config data to Pebble');
  }, function(error) {
    console.log('Failed to send config data!');
    console.log(JSON.stringify(error));
  });
});
