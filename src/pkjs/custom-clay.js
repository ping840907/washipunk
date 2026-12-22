module.exports = function(minified) {
  var clayConfig = this;

  function setVisible(keys, visible) {
    for (var i = 0; i < keys.length; i++) {
      var item = clayConfig.getItemByMessageKey(keys[i]);
      if (!item) continue;
      if (visible) {
        item.show();
      } else {
        item.hide();
      }
    }
  }

  clayConfig.on(clayConfig.EVENTS.AFTER_BUILD, function() {
    var useArabic = clayConfig.getItemByMessageKey('KEY_USE_ARABIC');
    var animEnabled = clayConfig.getItemByMessageKey('KEY_ANIMATION_ENABLED');
    var soundEnabled = clayConfig.getItemByMessageKey('KEY_SOUND_ENABLED');
    var quietEnabled = clayConfig.getItemByMessageKey('KEY_QUIET_HOURS_ENABLED');

    var chineseOnlyKeys = [
      'KEY_HOUR_UPPERCASE',
      'KEY_MINUTE_UPPERCASE',
      'KEY_USE_NIAN_SA',
      'KEY_MONTH_UPPERCASE',
      'KEY_DAY_UPPERCASE'
    ];
    var soundDetailKeys = [
      'KEY_SOUND_VOLUME',
      'KEY_SFX_TREAD_ENABLED',
      'KEY_SFX_GEAR_ENABLED',
      'KEY_SFX_FLIP_ENABLED',
      'KEY_QUIET_HOURS_ENABLED'
    ];
    var quietHourKeys = [
      'KEY_QUIET_START_HOUR',
      'KEY_QUIET_END_HOUR'
    ];

    function syncChineseOptions() {
      var showChinese = useArabic ? !useArabic.get() : true;
      setVisible(chineseOnlyKeys, showChinese);
    }

    function syncAnimAndSound() {
      var animOn = animEnabled ? !!animEnabled.get() : true;
      var soundOn = animOn && (soundEnabled ? !!soundEnabled.get() : true);
      var quietOn = soundOn && (quietEnabled ? !!quietEnabled.get() : false);

      setVisible(['KEY_SOUND_ENABLED'], animOn);
      setVisible(soundDetailKeys, soundOn);
      setVisible(quietHourKeys, quietOn);
    }

    if (useArabic) {
      useArabic.on('change', syncChineseOptions);
    }
    if (animEnabled) {
      animEnabled.on('change', syncAnimAndSound);
    }
    if (soundEnabled) {
      soundEnabled.on('change', syncAnimAndSound);
    }
    if (quietEnabled) {
      quietEnabled.on('change', syncAnimAndSound);
    }

    syncChineseOptions();
    syncAnimAndSound();
  });
};
