// Pixwag Color Date: settings page via @rebble/clay
var Clay = require('@rebble/clay');
var clayConfig = require('./config.json');

// Runs inside the settings page: only show the round-screen warning on round watches.
function customClay() {
  var clayConfig = this;
  clayConfig.on(clayConfig.EVENTS.AFTER_BUILD, function () {
    var info = clayConfig.meta && clayConfig.meta.activeWatchInfo;
    var platform = info && info.platform;
    // If the platform is unknown, keep the warning visible.
    if (platform && platform !== 'chalk' && platform !== 'gabbro') {
      clayConfig.getItemById('roundWarning').hide();
    }

    // The date color picker only matters when the custom color is on.
    var custom = clayConfig.getItemByMessageKey('CustomDateColor');
    var color = clayConfig.getItemById('dateColor');
    function sync() {
      if (custom.get()) color.show(); else color.hide();
    }
    custom.on('change', sync);
    sync();
  });
}

// Match the watch's own default: the date starts off on round watches, so the
// settings page does not turn it on the first time Save is pressed.
function isRound() {
  try {
    var p = Pebble.getActiveWatchInfo().platform;
    return p === 'chalk' || p === 'gabbro';
  } catch (e) {
    return false;
  }
}
if (isRound()) {
  (function find(items) {
    items.forEach(function (it) {
      if (it.messageKey === 'ShowDate') it.defaultValue = false;
      if (it.items) find(it.items);
    });
  })(clayConfig);
}

var clay = new Clay(clayConfig, customClay);
