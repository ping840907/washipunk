module.exports = function(minified) {
  var clayConfig = this;

  var I18N = {
    zh: {
      ids: {
        heading_title: '時律・機械履帶 設定',
        heading_colors: '調色',
        heading_numerals: '數字字樣',
        heading_format: '時間格式與版面',
        heading_anim: '動畫與機械音效',
        heading_inactive: '非活躍節能模式',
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
        KEY_ANIMATION_ENABLED: [
          '啟用翻轉與履帶動畫',
          '開啟後啟用翻轉與履帶動畫，並展開機械音效設定；關閉則靜態切換且不播放音效。'
        ],
        KEY_SOUND_ENABLED: [
          '啟用機械音效',
          '開啟後播放履帶、齒輪與字牌翻動音效，並展開音量、個別音效、Quiet Time 連動與安靜時段設定（手錶系統靜音時亦會自動靜音）。'
        ],
        KEY_SOUND_VOLUME: [
          '音效音量',
          '調整機械音效播放音量（5%～100%，預設 20%）。'
        ],
        KEY_SFX_TREAD_ENABLED: [
          '履帶滾動聲',
          '分鐘與星期履帶捲動時播放輕柔的履帶滾動聲。'
        ],
        KEY_SFX_GEAR_ENABLED: [
          '機械齒輪聲',
          '任何履帶捲動或字牌／字塊翻動時皆會播放細微齒輪運轉聲。'
        ],
        KEY_SFX_FLIP_ENABLED: [
          '字牌／字塊翻動聲',
          '小時、日期字塊與分／整／半／刻銘牌翻轉時播放翻動與定位聲。'
        ],
        KEY_FOLLOW_QUIET_TIME: [
          '跟隨手錶 Quiet Time（勿擾模式）',
          '開啟後，當手錶處於系統 Quiet Time 時自動靜音；可與下方安靜時段共存，兩者皆未觸發時才播放音效。'
        ],
        KEY_QUIET_HOURS_ENABLED: [
          '啟用安靜時段',
          '開啟後展開起訖時間設定，在指定時段內自動靜音（支援跨午夜，例如 23 時至 7 時）。'
        ],
        KEY_QUIET_START_HOUR: ['安靜時段開始（時，24 小時制）'],
        KEY_QUIET_END_HOUR: ['安靜時段結束（時，24 小時制）'],
        KEY_QUIET_DISABLE_ANIM: [
          '靜音期間同步停用動畫',
          '開啟後，當處於手錶 Quiet Time（已啟用連動）或自訂安靜時段內時，除靜音外亦會暫停翻轉與履帶動畫改為靜態切換（節省電量）。'
        ],
        KEY_INACTIVE_MODE: [
          '非活躍狀態行為',
          '手錶靜止達設定時間（或進入睡眠）時的省電方式；亮背光、甩腕輕敲、回到錶盤或恢復移動時立即喚醒。',
          ['關閉', '僅停用動畫與音效', '鐵捲簾休眠（喚醒拉開）']
        ],
        KEY_INACTIVE_MINUTES: [
          '靜止進入門檻（分鐘）',
          '連續無明顯移動達此分鐘數後進入非活躍狀態（1～60 分鐘，預設 10 分鐘）。'
        ],
        KEY_INACTIVE_FOLLOW_SLEEP: [
          '計入系統睡眠偵測',
          '開啟後，當 Pebble Health 偵測處於睡眠狀態時亦自動進入非活躍模式。'
        ]
      }
    },
    en: {
      ids: {
        heading_title: 'Mechanical Tread Settings',
        heading_colors: 'Colors',
        heading_numerals: 'Numerals',
        heading_format: 'Format & Layout',
        heading_anim: 'Animation & Mechanical Sound',
        heading_inactive: 'Inactivity & Power Saving',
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
        KEY_ANIMATION_ENABLED: [
          'Enable Flip & Tread Animations',
          'Enables block flip and tread rolling animations and shows sound options. Off switches statically without sound.'
        ],
        KEY_SOUND_ENABLED: [
          'Enable Mechanical Sound',
          'Plays tread, gear, and detent sounds and expands mixer, Quiet Time link & quiet hours (respects system mute).'
        ],
        KEY_SOUND_VOLUME: [
          'Sound Volume',
          'Adjusts mechanical sound volume (5%–100%, default 20%).'
        ],
        KEY_SFX_TREAD_ENABLED: [
          'Tread Rolling Sound',
          'Plays a gentle rolling sound while minute and weekday treads move.'
        ],
        KEY_SFX_GEAR_ENABLED: [
          'Gear Escapement Sound',
          'Plays fine escapement ticks whenever any tread rolls or block flips.'
        ],
        KEY_SFX_FLIP_ENABLED: [
          'Prism / Block Flip Sound',
          'Plays crisp metallic detent clicks when hour, date, or minute unit prisms flip.'
        ],
        KEY_FOLLOW_QUIET_TIME: [
          'Follow Watch Quiet Time',
          'Mutes mechanical sounds while the watch is in system Quiet Time. Coexists with Quiet Hours below; sounds play only when neither is active.'
        ],
        KEY_QUIET_HOURS_ENABLED: [
          'Enable Quiet Hours',
          'Expands start/end sliders to mute automatically during the selected hours (supports overnight, e.g. 23 to 7).'
        ],
        KEY_QUIET_START_HOUR: ['Quiet Hours Start (24h)'],
        KEY_QUIET_END_HOUR: ['Quiet Hours End (24h)'],
        KEY_QUIET_DISABLE_ANIM: [
          'Disable Animations During Quiet',
          'When on, pauses flip & tread animations (switches statically to save battery) whenever followed Quiet Time or Quiet Hours is active.'
        ],
        KEY_INACTIVE_MODE: [
          'Inactive Behavior',
          'Power-saving action when the watch stays still for the threshold (or during sleep); wakes immediately on backlight, wrist flick, app focus, or movement.',
          ['Off', 'Disable Animations & Sound', 'Shutter Sleep (Opens on Wake)']
        ],
        KEY_INACTIVE_MINUTES: [
          'Stillness Timeout (Minutes)',
          'Minutes without notable motion before entering inactive mode (1–60 min, default 10).'
        ],
        KEY_INACTIVE_FOLLOW_SLEEP: [
          'Include System Sleep Detection',
          'Also enters inactive mode automatically when Pebble Health detects you are sleeping.'
        ]
      }
    },
    ja: {
      ids: {
        heading_title: '時律・機械ベルト 設定',
        heading_colors: 'カラー',
        heading_numerals: '数字スタイル',
        heading_format: '時刻フォーマットと配置',
        heading_anim: 'アニメーションと機械音',
        heading_inactive: '非アクティブ省電力',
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
        KEY_ANIMATION_ENABLED: [
          '回転・ベルトアニメーションを有効化',
          'オンでアニメーションと機械音設定を展開します。オフ時は静止切替となり音も鳴りません。'
        ],
        KEY_SOUND_ENABLED: [
          '機械音を有効化',
          'オンでベルト・歯車・回転音を再生し、音量・個別音・Quiet Time 連動・消音時間帯の設定を展開します（本体の消音設定も反映）。'
        ],
        KEY_SOUND_VOLUME: [
          '音量',
          '機械音の再生音量を調整します（5%〜100%、既定 20%）。'
        ],
        KEY_SFX_TREAD_ENABLED: [
          'ベルト回転音',
          '分および曜日のベルト送りに合わせて柔らかな回転音を再生します。'
        ],
        KEY_SFX_GEAR_ENABLED: [
          '歯車・脱進機音',
          'ベルト送りや文字ブロック回転時に繊細な歯車音を再生します。'
        ],
        KEY_SFX_FLIP_ENABLED: [
          'プレート／ブロック回転音',
          '時・日付ブロックおよび分／整／半／刻プレート回転時にクリック音を再生します。'
        ],
        KEY_FOLLOW_QUIET_TIME: [
          '本体の Quiet Time に連動',
          'オン時、本体が Quiet Time（おやすみモード）の間は自動消音します。下のおやすみ時間帯と併用でき、両方とも非該当のときのみ再生します。'
        ],
        KEY_QUIET_HOURS_ENABLED: [
          'おやすみ時間帯を有効化',
          '開始・終了時刻を展開し、指定時間帯は自動消音します（例：23時〜7時の日またぎ対応）。'
        ],
        KEY_QUIET_START_HOUR: ['消音開始時刻（時・24時間制）'],
        KEY_QUIET_END_HOUR: ['消音終了時刻（時・24時間制）'],
        KEY_QUIET_DISABLE_ANIM: [
          '消音中はアニメーションも停止',
          'オン時、連動中の Quiet Time またはおやすみ時間帯の間は消音に加えてアニメーションも停止し、静止切替にします（省電力）。'
        ],
        KEY_INACTIVE_MODE: [
          '非アクティブ時の動作',
          '静止時間がしきい値に達したとき（または睡眠中）の省電力動作。バックライト点灯・手首の振り・復帰・動き再開で即座に解除されます。',
          ['オフ', 'アニメーションと機械音を停止', 'シャッター休止（復帰時に開く）']
        ],
        KEY_INACTIVE_MINUTES: [
          '静止判定時間（分）',
          '目立った動きがない状態がこの分数続くと非アクティブに移行します（1〜60分、既定 10分）。'
        ],
        KEY_INACTIVE_FOLLOW_SLEEP: [
          'システムの睡眠検出を含める',
          'オン時、Pebble Health が睡眠中と判定した際も自動的に非アクティブモードに入ります。'
        ]
      }
    }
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

  var NO_SPEAKER_COPY = {
    zh: {
      heading_anim: '動畫',
      anim_desc: '開啟後啟用翻轉與履帶動畫；關閉則靜態切換。',
      inactive_opt1: '僅停用動畫'
    },
    en: {
      heading_anim: 'Animation',
      anim_desc: 'Enables block flip and tread rolling animations. Off switches statically.',
      inactive_opt1: 'Disable Animations Only'
    },
    ja: {
      heading_anim: 'アニメーション',
      anim_desc: 'オンで回転・ベルトアニメーションを有効化します。オフ時は静止切替となります。',
      inactive_opt1: 'アニメーションのみ停止'
    }
  };

  function applyLanguage(lang, hasSpeaker) {
    var pack = I18N[lang] || I18N.zh;
    var nsPack = NO_SPEAKER_COPY[lang] || NO_SPEAKER_COPY.zh;
    var idKey;
    for (idKey in pack.ids) {
      if (Object.prototype.hasOwnProperty.call(pack.ids, idKey)) {
        var idItem = clayConfig.getItemById(idKey);
        if (idItem) {
          var idText = (!hasSpeaker && idKey === 'heading_anim')
            ? nsPack.heading_anim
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
          var descText = (!hasSpeaker && mKey === 'KEY_ANIMATION_ENABLED')
            ? nsPack.anim_desc
            : entry[1];
          keyItem.$element.select('.description').set('innerHTML', descText);
        }
        if (entry.length > 2 && entry[2] && keyItem.$manipulatorTarget) {
          var $opts = keyItem.$manipulatorTarget.select('option');
          var labels = entry[2];
          for (var oi = 0; oi < labels.length && oi < $opts.length; oi++) {
            var optLabel = (!hasSpeaker && mKey === 'KEY_INACTIVE_MODE' && oi === 1)
              ? nsPack.inactive_opt1
              : labels[oi];
            $opts[oi].innerHTML = optLabel;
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
    var followQuiet = clayConfig.getItemByMessageKey('KEY_FOLLOW_QUIET_TIME');
    var quietEnabled = clayConfig.getItemByMessageKey('KEY_QUIET_HOURS_ENABLED');
    var inactiveMode = clayConfig.getItemByMessageKey('KEY_INACTIVE_MODE');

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
      'KEY_SFX_FLIP_ENABLED',
      'KEY_FOLLOW_QUIET_TIME',
      'KEY_QUIET_HOURS_ENABLED'
    ];
    var quietHourKeys = [
      'KEY_QUIET_START_HOUR',
      'KEY_QUIET_END_HOUR'
    ];
    var inactiveDetailKeys = [
      'KEY_INACTIVE_MINUTES',
      'KEY_INACTIVE_FOLLOW_SLEEP'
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

    function syncAnimAndSound() {
      if (!hasSpeaker) {
        setVisible(['KEY_SOUND_ENABLED'], false);
        setVisible(soundDetailKeys, false);
        setVisible(quietHourKeys, false);
        setVisible(['KEY_QUIET_DISABLE_ANIM'], false);
        return;
      }
      var animOn = animEnabled ? !!animEnabled.get() : true;
      var soundOn = animOn && (soundEnabled ? !!soundEnabled.get() : true);
      var followOn = soundOn && (followQuiet ? !!followQuiet.get() : true);
      var quietOn = soundOn && (quietEnabled ? !!quietEnabled.get() : false);

      setVisible(['KEY_SOUND_ENABLED'], animOn);
      setVisible(soundDetailKeys, soundOn);
      setVisible(quietHourKeys, quietOn);
      setVisible(['KEY_QUIET_DISABLE_ANIM'], followOn || quietOn);
    }

    function syncInactiveOptions() {
      var modeVal = inactiveMode ? String(inactiveMode.get()) : '0';
      setVisible(inactiveDetailKeys, modeVal !== '0');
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
      animEnabled.on('change', syncAnimAndSound);
    }
    if (soundEnabled) {
      soundEnabled.on('change', syncAnimAndSound);
    }
    if (followQuiet) {
      followQuiet.on('change', syncAnimAndSound);
    }
    if (quietEnabled) {
      quietEnabled.on('change', syncAnimAndSound);
    }
    if (inactiveMode) {
      inactiveMode.on('change', syncInactiveOptions);
    }

    applyLanguage(langSelect ? langSelect.get() : 'zh', hasSpeaker);
    syncChineseOptions();
    syncAnimAndSound();
    syncInactiveOptions();
  });
};
