var Clay = require('@rebble/clay');
var clayConfig = require('./config.json');
var customClay = require('./custom-clay');
var clay = new Clay(clayConfig, customClay, { autoHandleEvents: false });

function getWatchCaps() {
  var platform = 'emery';
  try {
    if (typeof Pebble !== 'undefined' && typeof Pebble.getActiveWatchInfo === 'function') {
      var info = Pebble.getActiveWatchInfo();
      if (info && info.platform) {
        platform = info.platform;
      }
    }
  } catch (err) {
    console.log('Failed to read watch info: ' + err);
  }
  return {
    platform: platform,
    hasSpeaker: (platform === 'emery' || platform === 'flint'),
    isBW: (platform === 'diorite' || platform === 'flint' || platform === 'aplite')
  };
}

var SOUND_KEYS = [
  'KEY_SOUND_ENABLED',
  'KEY_SOUND_VOLUME',
  'KEY_SFX_TREAD_ENABLED',
  'KEY_SFX_GEAR_ENABLED',
  'KEY_SFX_FLIP_ENABLED'
];

var RULE_KEYS = [
  'KEY_RULE_QUIET_TIME',
  'KEY_RULE_SCHEDULE',
  'KEY_RULE_IDLE',
  'KEY_RULE_SLEEP'
];

var COLOR_KEYS = [
  'KEY_COLOR_CHASSIS_BG',
  'KEY_COLOR_MECH',
  'KEY_COLOR_PAPER',
  'KEY_COLOR_HOUR_TEXT',
  'KEY_COLOR_MINUTE_TEXT',
  'KEY_COLOR_DATE_TEXT',
  'KEY_COLOR_TREAD_DIM',
  'KEY_COLOR_ACCENT'
];

Pebble.addEventListener('showConfiguration', function() {
  var saved = {};
  try {
    saved = JSON.parse(localStorage.getItem('clay-settings')) || {};
  } catch (e) {
    console.log('Failed to read clay-settings: ' + e);
  }
  var caps = getWatchCaps();
  clay.meta.userData = {
    hasSavedLang: !!saved.UI_LANG,
    hasSpeaker: caps.hasSpeaker,
    isBW: caps.isBW,
    platform: caps.platform
  };
  Pebble.openURL(clay.generateUrl());
});

Pebble.addEventListener('webviewclosed', function(e) {
  if (!e || !e.response) {
    return;
  }
  var dict = clay.getSettings(e.response, false);
  delete dict.UI_LANG;
  var caps = getWatchCaps();
  var i;
  if (!caps.hasSpeaker) {
    for (i = 0; i < SOUND_KEYS.length; i++) {
      delete dict[SOUND_KEYS[i]];
    }
  }
  if (caps.isBW) {
    for (i = 0; i < COLOR_KEYS.length; i++) {
      delete dict[COLOR_KEYS[i]];
    }
  }
  if (Object.prototype.hasOwnProperty.call(dict, 'KEY_WEEKDAY_STYLE')) {
    var wsRaw = dict.KEY_WEEKDAY_STYLE;
    var wsVal = (typeof wsRaw === 'object' && wsRaw) ? wsRaw.value : wsRaw;
    var wsNum = parseInt(wsVal, 10);
    dict.KEY_WEEKDAY_STYLE = { value: isNaN(wsNum) ? 0 : wsNum };
  }
  for (i = 0; i < RULE_KEYS.length; i++) {
    var rk = RULE_KEYS[i];
    if (Object.prototype.hasOwnProperty.call(dict, rk)) {
      var rRaw = dict[rk];
      var rVal = (typeof rRaw === 'object' && rRaw) ? rRaw.value : rRaw;
      var rNum = parseInt(rVal, 10);
      if (isNaN(rNum) || rNum < 0 || rNum > 3) {
        rNum = 0;
      }
      if (!caps.hasSpeaker && rNum === 1) {
        rNum = 0;
      }
      dict[rk] = { value: rNum };
    }
  }
  Pebble.sendAppMessage(Clay.prepareSettingsForAppMessage(dict), function() {
    console.log('Sent config data to Pebble');
  }, function(error) {
    console.log('Failed to send config data!');
    console.log(JSON.stringify(error));
  });
});
