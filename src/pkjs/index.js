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
  Pebble.sendAppMessage(Clay.prepareSettingsForAppMessage(dict), function() {
    console.log('Sent config data to Pebble');
  }, function(error) {
    console.log('Failed to send config data!');
    console.log(JSON.stringify(error));
  });
});
