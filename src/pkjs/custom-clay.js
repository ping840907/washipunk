module.exports = function(minified) {
  var clayConfig = this;

  var RULE_KEYS = [
    'KEY_RULE_QUIET_TIME',
    'KEY_RULE_SCHEDULE',
    'KEY_RULE_IDLE',
    'KEY_RULE_SLEEP'
  ];

  var POWER_LEVEL_LABELS = {
    zh: ['關閉', '僅靜音', '停用動畫', '關起鐵捲簾'],
    en: ['Off', 'Mute Only', 'Disable Animations', 'Shutter Sleep'],
    ja: ['オフ', '消音のみ', 'アニメ停止', 'シャッター休止']
  };

  var I18N = {
    zh: {
      ids: {
        heading_title: '時律・機械履帶 設定',
        heading_colors: '調色',
        heading_numerals: '數字字樣',
        heading_format: '時間格式與版面',
        heading_anim: '動畫與機械音效',
        heading_power: '省電與安靜規則',
        text_power_rules: '多條規則重疊時，自動套用最省電的一項；鐵捲簾於亮背光、輕敲或移動時拉開。',
        btn_submit: '儲存設定'
      },
      keys: {
        UI_LANG: ['設定介面語言'],
        KEY_COLOR_CHASSIS_BG: ['底艙背景色'],
        KEY_COLOR_MECH: ['機械結構色（齒輪／夾板／滾軸）'],
        KEY_COLOR_PAPER: ['字塊與履帶底色'],
        KEY_COLOR_HOUR_TEXT: ['小時文字色'],
        KEY_COLOR_MINUTE_TEXT: ['分鐘文字色'],
        KEY_COLOR_DATE_TEXT: ['星期與日期文字色'],
        KEY_COLOR_TREAD_DIM: ['履帶非當前文字色（露出字元）'],
        KEY_COLOR_ACCENT: ['點綴色（指針／軸心）'],
        KEY_USE_ARABIC: [
          '使用阿拉伯數字（源流明體）',
          '關閉時使用漢字數字並展開下方漢字專用選項；開啟後改以源流明體阿拉伯數字顯示並自動收折。'
        ],
        KEY_HOUR_UPPERCASE: ['小時使用大寫（壹貳參）'],
        KEY_MINUTE_UPPERCASE: ['分鐘使用大寫（壹貳參）'],
        KEY_USE_NIAN_SA: ['分鐘使用「廿」「卅」縮寫'],
        KEY_MONTH_UPPERCASE: ['月份使用大寫（壹貳參）'],
        KEY_DAY_UPPERCASE: ['日期使用大寫（壹貳參）'],
        KEY_JP_DAIJI: [
          '大寫改用日文漢字（壱弐参漆）',
          '將大寫數字中的「壹、貳、參、柒」替換為日文大字「壱、弐、参、漆」（僅在開啟任一大寫選項時顯示）。'
        ],
        KEY_HOUR_USE_DIAN: ['小時單位使用「點」（關閉為「時」）'],
        KEY_HOUR_PAD_ZERO: ['小時個位補零（如 零參點／03點）'],
        KEY_MINUTE_PAD_ZERO: ['分鐘個位補零（如 〇五分／05分）'],
        KEY_MIN_ZHENG_BAN: [
          '整點／半點顯示「整」「半」',
          '於整點（:00）與半點（:30）將分字銘牌翻轉為「整」或「半」。'
        ],
        KEY_MIN_KE: [
          '一刻／三刻顯示「一刻」「三刻」',
          '於 15 分（:15）與 45 分（:45）將分字銘牌翻轉為「刻」，顯示為「一刻／三刻」（大寫為「壹刻／參刻」，阿拉伯數字為「1刻／3刻」）。'
        ],
        KEY_MIN_SLOPE_REVERSE: ['分鐘履帶改為右上→左下（／）'],
        KEY_WEEKDAY_STYLE: [
          '星期記法',
          '可選擇中文小寫（週日～週六）、中文大寫（週壹～週陸）或日本制單字置中（日～土）。',
          ['中文小寫（週一～週六）', '中文大寫（週壹～週陸）', '日本制（日月火水木金土）']
        ],
        KEY_ANIMATION_ENABLED: ['啟用翻轉與履帶動畫'],
        KEY_SOUND_ENABLED: ['啟用機械音效'],
        KEY_SOUND_VOLUME: ['音效音量'],
        KEY_SFX_TREAD_ENABLED: ['履帶滾動聲'],
        KEY_SFX_GEAR_ENABLED: ['機械齒輪聲'],
        KEY_SFX_FLIP_ENABLED: ['字牌／字塊翻動聲'],
        KEY_RULE_QUIET_TIME: ['系統勿擾（Quiet Time）'],
        KEY_RULE_SCHEDULE: ['自訂排程時段'],
        KEY_QUIET_START_HOUR: ['開始時間（時）'],
        KEY_QUIET_END_HOUR: ['結束時間（時）'],
        KEY_RULE_IDLE: ['手錶靜止（非活躍）'],
        KEY_INACTIVE_MINUTES: ['靜止門檻（分鐘）'],
        KEY_RULE_SLEEP: ['偵測入睡（Health）']
      }
    },
    en: {
      ids: {
        heading_title: 'Mechanical Tread Settings',
        heading_colors: 'Colors',
        heading_numerals: 'Numerals',
        heading_format: 'Format & Layout',
        heading_anim: 'Animation & Sound',
        heading_power: 'Power Saving & Quiet Rules',
        text_power_rules: 'When rules overlap, the strictest one applies. Shutter opens on backlight, tap, or motion.',
        btn_submit: 'Save Settings'
      },
      keys: {
        UI_LANG: ['Settings Language'],
        KEY_COLOR_CHASSIS_BG: ['Chassis Background'],
        KEY_COLOR_MECH: ['Mechanism (Gears / Bridges / Rollers)'],
        KEY_COLOR_PAPER: ['Tile & Tread Base'],
        KEY_COLOR_HOUR_TEXT: ['Hour Text'],
        KEY_COLOR_MINUTE_TEXT: ['Minute Text'],
        KEY_COLOR_DATE_TEXT: ['Weekday & Date Text'],
        KEY_COLOR_TREAD_DIM: ['Tread Dimmed Text (Adjacent Glyphs)'],
        KEY_COLOR_ACCENT: ['Accent (Pointers / Pivots)'],
        KEY_USE_ARABIC: [
          'Use Arabic Numerals (GenRyuMin)',
          'When off, displays Chinese/Kanji numerals and expands options below. When on, switches to GenRyuMin Arabic numerals and hides them.'
        ],
        KEY_HOUR_UPPERCASE: ['Hour Formal Numerals (壹貳參)'],
        KEY_MINUTE_UPPERCASE: ['Minute Formal Numerals (壹貳參)'],
        KEY_USE_NIAN_SA: ['Use 「廿」「卅」 Shorthand for 20/30'],
        KEY_MONTH_UPPERCASE: ['Month Formal Numerals (壹貳參)'],
        KEY_DAY_UPPERCASE: ['Day Formal Numerals (壹貳參)'],
        KEY_JP_DAIJI: [
          'Use Japanese Daiji (壱弐参漆)',
          'Replaces 壹, 貳, 參, 柒 with Japanese Daiji 壱, 弐, 参, 漆 (shown only when any formal numeral toggle is on).'
        ],
        KEY_HOUR_USE_DIAN: ['Use 「點」 for Hour (Off = 「時」)'],
        KEY_HOUR_PAD_ZERO: ['Pad Single-Digit Hour (e.g. 零參點 / 03點)'],
        KEY_MINUTE_PAD_ZERO: ['Pad Single-Digit Minute (e.g. 〇五分 / 05分)'],
        KEY_MIN_ZHENG_BAN: [
          'Show 「整」 / 「半」 at :00 / :30',
          'Rotates the minute unit prism to 「整」 on the hour (:00) and 「半」 on the half hour (:30).'
        ],
        KEY_MIN_KE: [
          'Show 「一刻」 / 「三刻」 at :15 / :45',
          'Rotates the minute unit prism to 「刻」 at :15 and :45 (formal: 壹刻/參刻, Arabic: 1刻/3刻).'
        ],
        KEY_MIN_SLOPE_REVERSE: ['Reverse Minute Tread Slope (／)'],
        KEY_WEEKDAY_STYLE: [
          'Weekday Style',
          'Choose Chinese lowercase (週日–週六), Chinese formal (週壹–週陸), or Japanese centered (日–土).',
          ['Chinese Lowercase (週一–週六)', 'Chinese Formal (週壹–週陸)', 'Japanese (日月火水木金土)']
        ],
        KEY_ANIMATION_ENABLED: ['Flip & Tread Animations'],
        KEY_SOUND_ENABLED: ['Mechanical Sound'],
        KEY_SOUND_VOLUME: ['Sound Volume'],
        KEY_SFX_TREAD_ENABLED: ['Tread Rolling'],
        KEY_SFX_GEAR_ENABLED: ['Gear Escapement'],
        KEY_SFX_FLIP_ENABLED: ['Block & Prism Flip'],
        KEY_RULE_QUIET_TIME: ['Watch Quiet Time'],
        KEY_RULE_SCHEDULE: ['Scheduled Hours'],
        KEY_QUIET_START_HOUR: ['Start Hour (24h)'],
        KEY_QUIET_END_HOUR: ['End Hour (24h)'],
        KEY_RULE_IDLE: ['Watch Stillness (Idle)'],
        KEY_INACTIVE_MINUTES: ['Stillness Timeout (Min)'],
        KEY_RULE_SLEEP: ['Sleep Detection (Health)']
      }
    },
    ja: {
      ids: {
        heading_title: '時律・機械ベルト 設定',
        heading_colors: 'カラー',
        heading_numerals: '数字スタイル',
        heading_format: '時刻フォーマットと配置',
        heading_anim: 'アニメーションと機械音',
        heading_power: '省電力・おやすみルール',
        text_power_rules: '複数条件が重なる場合は最も省電力な設定を優先。シャッターは点灯・タップ・動きで開きます。',
        btn_submit: '設定を保存'
      },
      keys: {
        UI_LANG: ['表示言語'],
        KEY_COLOR_CHASSIS_BG: ['シャーシ背景色'],
        KEY_COLOR_MECH: ['機構色（歯車／ブリッジ／ローラー）'],
        KEY_COLOR_PAPER: ['文字ブロック・ベルト地色'],
        KEY_COLOR_HOUR_TEXT: ['時 文字色'],
        KEY_COLOR_MINUTE_TEXT: ['分 文字色'],
        KEY_COLOR_DATE_TEXT: ['曜日・日付 文字色'],
        KEY_COLOR_TREAD_DIM: ['ベルト非現在文字色（露出文字）'],
        KEY_COLOR_ACCENT: ['アクセント色（指針／軸心）'],
        KEY_USE_ARABIC: [
          'アラビア数字を使用（源流明体）',
          'オフ時は漢字数字を使用し下の漢字向け設定を展開します。オン時は源流明体のアラビア数字で表示し自動的に折りたたみます。'
        ],
        KEY_HOUR_UPPERCASE: ['時を大字にする（壹貳參）'],
        KEY_MINUTE_UPPERCASE: ['分を大字にする（壹貳參）'],
        KEY_USE_NIAN_SA: ['分に「廿」「卅」略記を使用'],
        KEY_MONTH_UPPERCASE: ['月を大字にする（壹貳參）'],
        KEY_DAY_UPPERCASE: ['日を大字にする（壹貳參）'],
        KEY_JP_DAIJI: [
          '大字を日本の新字体にする（壱弐参漆）',
          '大字の「壹・貳・參・柒」を日本の大字「壱・弐・参・漆」に置き換えます（いずれかの大字設定がオンの時のみ表示）。'
        ],
        KEY_HOUR_USE_DIAN: ['時の単位に「點」を使用（オフは「時」）'],
        KEY_HOUR_PAD_ZERO: ['時の1桁をゼロ埋め（例：零參點／03點）'],
        KEY_MINUTE_PAD_ZERO: ['分の1桁をゼロ埋め（例：〇五分／05分）'],
        KEY_MIN_ZHENG_BAN: [
          '正時／半に「整」「半」を表示',
          '正時（:00）と半（:30）に分単位プレートを「整」または「半」に回転させます。'
        ],
        KEY_MIN_KE: [
          '15分／45分に「一刻」「三刻」を表示',
          ':15 と :45 に分単位プレートを「刻」に回転させます（大字は「壹刻／參刻」、アラビア数字は「1刻／3刻」）。'
        ],
        KEY_MIN_SLOPE_REVERSE: ['分ベルトの傾きを右上→左下（／）にする'],
        KEY_WEEKDAY_STYLE: [
          '曜日表記',
          '中国語小字（週日〜週六）・中国語大字（週壹〜週陸）・日本式中央1文字（日〜土）から選択します。',
          ['中国語・小字（週一〜週六）', '中国語・大字（週壹〜週陸）', '日本式（日月火水木金土）']
        ],
        KEY_ANIMATION_ENABLED: ['回転・ベルトアニメーション'],
        KEY_SOUND_ENABLED: ['機械音'],
        KEY_SOUND_VOLUME: ['音量'],
        KEY_SFX_TREAD_ENABLED: ['ベルト回転音'],
        KEY_SFX_GEAR_ENABLED: ['歯車・脱進機音'],
        KEY_SFX_FLIP_ENABLED: ['プレート・ブロック回転音'],
        KEY_RULE_QUIET_TIME: ['本体 Quiet Time'],
        KEY_RULE_SCHEDULE: ['指定時間帯'],
        KEY_QUIET_START_HOUR: ['開始時刻（時）'],
        KEY_QUIET_END_HOUR: ['終了時刻（時）'],
        KEY_RULE_IDLE: ['静止時（非アクティブ）'],
        KEY_INACTIVE_MINUTES: ['静止判定（分）'],
        KEY_RULE_SLEEP: ['睡眠検出（Health）']
      }
    }
  };

  var NO_SPEAKER_HEADING = {
    zh: '動畫',
    en: 'Animation',
    ja: 'アニメーション'
  };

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

  function rebuildRuleSelect(item, labels, allowMute, allowNoAnim) {
    if (!item || !item.$manipulatorTarget) return;
    var selectEl = item.$manipulatorTarget[0];
    if (!selectEl) return;

    var curVal = String(item.get());
    var allowed = ['0'];
    if (allowMute) allowed.push('1');
    if (allowNoAnim) allowed.push('2');
    allowed.push('3');

    var nextVal = (allowed.indexOf(curVal) !== -1) ? curVal : '0';

    while (selectEl.firstChild) {
      selectEl.removeChild(selectEl.firstChild);
    }
    for (var i = 0; i < allowed.length; i++) {
      var v = allowed[i];
      var opt = document.createElement('option');
      opt.value = v;
      opt.textContent = labels[parseInt(v, 10)] || v;
      opt.className = 'item-select-option';
      selectEl.appendChild(opt);
    }
    selectEl.value = nextVal;

    var selIdx = selectEl.selectedIndex;
    if (selIdx >= 0 && selectEl.options[selIdx]) {
      item.$element.select('.value').set('innerHTML', selectEl.options[selIdx].innerHTML);
    }
  }

  function applyLanguage(lang, hasSpeaker) {
    var pack = I18N[lang] || I18N.zh;
    var idKey;
    for (idKey in pack.ids) {
      if (Object.prototype.hasOwnProperty.call(pack.ids, idKey)) {
        var idItem = clayConfig.getItemById(idKey);
        if (idItem) {
          var idText = (!hasSpeaker && idKey === 'heading_anim')
            ? (NO_SPEAKER_HEADING[lang] || NO_SPEAKER_HEADING.zh)
            : pack.ids[idKey];
          idItem.set(idText);
        }
      }
    }
    var mKey;
    for (mKey in pack.keys) {
      if (Object.prototype.hasOwnProperty.call(pack.keys, mKey)) {
        var keyItem = clayConfig.getItemByMessageKey(mKey);
        if (!keyItem) continue;
        var entry = pack.keys[mKey];
        keyItem.$element.select('.label').set('innerHTML', entry[0]);
        if (entry.length > 1) {
          keyItem.$element.select('.description').set('innerHTML', entry[1]);
        }
        if (entry.length > 2 && entry[2] && keyItem.$manipulatorTarget) {
          var $opts = keyItem.$manipulatorTarget.select('option');
          var labels = entry[2];
          for (var oi = 0; oi < labels.length && oi < $opts.length; oi++) {
            $opts[oi].innerHTML = labels[oi];
          }
          var selIdx = keyItem.$manipulatorTarget.get('selectedIndex');
          if (selIdx >= 0 && selIdx < $opts.length && $opts[selIdx]) {
            keyItem.$element.select('.value').set('innerHTML', $opts[selIdx].innerHTML);
          }
        }
      }
    }
  }

  clayConfig.on(clayConfig.EVENTS.AFTER_BUILD, function() {
    var userData = (clayConfig.meta && clayConfig.meta.userData) ? clayConfig.meta.userData : {};
    var hasSpeaker = (userData.hasSpeaker !== false);
    var isBW = !!userData.isBW;

    var langSelect = clayConfig.getItemByMessageKey('UI_LANG');
    var useArabic = clayConfig.getItemByMessageKey('KEY_USE_ARABIC');
    var hourUpper = clayConfig.getItemByMessageKey('KEY_HOUR_UPPERCASE');
    var minuteUpper = clayConfig.getItemByMessageKey('KEY_MINUTE_UPPERCASE');
    var monthUpper = clayConfig.getItemByMessageKey('KEY_MONTH_UPPERCASE');
    var dayUpper = clayConfig.getItemByMessageKey('KEY_DAY_UPPERCASE');
    var weekdayStyle = clayConfig.getItemByMessageKey('KEY_WEEKDAY_STYLE');
    var animEnabled = clayConfig.getItemByMessageKey('KEY_ANIMATION_ENABLED');
    var soundEnabled = clayConfig.getItemByMessageKey('KEY_SOUND_ENABLED');
    var ruleSchedule = clayConfig.getItemByMessageKey('KEY_RULE_SCHEDULE');
    var ruleIdle = clayConfig.getItemByMessageKey('KEY_RULE_IDLE');

    var colorKeys = [
      'KEY_COLOR_CHASSIS_BG',
      'KEY_COLOR_MECH',
      'KEY_COLOR_PAPER',
      'KEY_COLOR_HOUR_TEXT',
      'KEY_COLOR_MINUTE_TEXT',
      'KEY_COLOR_DATE_TEXT',
      'KEY_COLOR_TREAD_DIM',
      'KEY_COLOR_ACCENT'
    ];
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
      'KEY_SFX_FLIP_ENABLED'
    ];
    var scheduleHourKeys = [
      'KEY_QUIET_START_HOUR',
      'KEY_QUIET_END_HOUR'
    ];

    function syncChineseOptions() {
      var showChinese = useArabic ? !useArabic.get() : true;
      var weekUpperOn = weekdayStyle ? (String(weekdayStyle.get()) === '1') : false;
      setVisible(chineseOnlyKeys, showChinese);
      var anyUpper = (showChinese && (
                        (hourUpper && hourUpper.get()) ||
                        (minuteUpper && minuteUpper.get()) ||
                        (monthUpper && monthUpper.get()) ||
                        (dayUpper && dayUpper.get())
                     )) ||
                     weekUpperOn;
      setVisible(['KEY_JP_DAIJI'], !!anyUpper);
    }

    function syncRuleDetails() {
      var schedOn = ruleSchedule ? (String(ruleSchedule.get()) !== '0') : false;
      var idleOn = ruleIdle ? (String(ruleIdle.get()) !== '0') : false;
      setVisible(scheduleHourKeys, schedOn);
      setVisible(['KEY_INACTIVE_MINUTES'], idleOn);
    }

    function syncAnimAndRules() {
      var animOn = animEnabled ? !!animEnabled.get() : true;
      var soundOn = hasSpeaker && animOn && (soundEnabled ? !!soundEnabled.get() : true);

      if (!hasSpeaker) {
        setVisible(['KEY_SOUND_ENABLED'], false);
        setVisible(soundDetailKeys, false);
      } else {
        setVisible(['KEY_SOUND_ENABLED'], animOn);
        setVisible(soundDetailKeys, soundOn);
      }

      var curLang = langSelect ? langSelect.get() : 'zh';
      var lvlLabels = POWER_LEVEL_LABELS[curLang] || POWER_LEVEL_LABELS.zh;
      for (var i = 0; i < RULE_KEYS.length; i++) {
        var rItem = clayConfig.getItemByMessageKey(RULE_KEYS[i]);
        rebuildRuleSelect(rItem, lvlLabels, soundOn, animOn);
      }
      syncRuleDetails();
    }

    if (isBW) {
      var colorHeading = clayConfig.getItemById('heading_colors');
      if (colorHeading) {
        colorHeading.hide();
      }
      setVisible(colorKeys, false);
    }

    var hasSaved = !!userData.hasSavedLang;
    if (!hasSaved && typeof navigator !== 'undefined' && navigator.language) {
      var detected = 'en';
      if (/^ja/i.test(navigator.language)) {
        detected = 'ja';
      } else if (/^zh/i.test(navigator.language)) {
        detected = 'zh';
      }
      if (langSelect && langSelect.get() !== detected) {
        langSelect.set(detected);
      }
    }

    if (langSelect) {
      langSelect.on('change', function() {
        applyLanguage(langSelect.get(), hasSpeaker);
        syncAnimAndRules();
      });
    }

    if (useArabic) {
      useArabic.on('change', syncChineseOptions);
    }
    if (hourUpper) {
      hourUpper.on('change', syncChineseOptions);
    }
    if (minuteUpper) {
      minuteUpper.on('change', syncChineseOptions);
    }
    if (monthUpper) {
      monthUpper.on('change', syncChineseOptions);
    }
    if (dayUpper) {
      dayUpper.on('change', syncChineseOptions);
    }
    if (weekdayStyle) {
      weekdayStyle.on('change', syncChineseOptions);
    }
    if (animEnabled) {
      animEnabled.on('change', syncAnimAndRules);
    }
    if (soundEnabled) {
      soundEnabled.on('change', syncAnimAndRules);
    }
    if (ruleSchedule) {
      ruleSchedule.on('change', syncRuleDetails);
    }
    if (ruleIdle) {
      ruleIdle.on('change', syncRuleDetails);
    }

    applyLanguage(langSelect ? langSelect.get() : 'zh', hasSpeaker);
    syncChineseOptions();
    syncAnimAndRules();
  });
};
