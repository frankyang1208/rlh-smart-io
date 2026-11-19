<?php
if (!isset($timezones)) {
    $timezones = [
        -12 => ["(GMT-12:00) International Date Line West", "Etc/GMT-12"],
        -11 => ["(GMT-11:00) Midway Island, Samoa", "Etc/GMT-11"],
        -10 => ["(GMT-10:00) Hawaii", "America/Adak"],
        -9  => ["(GMT-09:00) Alaska", "America/Anchorage"],
        -8  => ["(GMT-08:00) Pacific Time (US & Canada)", "America/Los_Angeles"],
        -7  => ["(GMT-07:00) Arizona", "America/Denver"],
        -6  => ["(GMT-06:00) Central Time (US & Canada)", "America/Chicago"],
        -5  => ["(GMT-05:00) Eastern Time (US & Canada)", "America/New_York"],
        -4  => ["(GMT-04:00) Atlantic Time (Canada)", "America/New_York"],
        -3  => ["(GMT-03:00) Brasilia", "Etc/GMT-3"],
        -2  => ["(GMT-02:00) Mid-Atlantic", "Etc/GMT-2"],
        -1  => ["(GMT-01:00) Cape Verde Is.", "Etc/GMT-1"],
         0  => ["(GMT+00:00) Greenwich Mean Time : Dublin, Edinburgh, Lisbon, London", "Europe/London"],
         1  => ["(GMT+01:00) Amsterdam, Berlin, Bern, Rome, Stockholm, Vienna", "Europe/Amsterdam"],
         2  => ["(GMT+02:00) Helsinki, Kyiv, Riga, Sofia, Tallinn, Vilnius", "Etc/GMT+2"],
         3  => ["(GMT+03:00) Moscow, St. Petersburg, Volgograd", "Europe/Moscow"],
         4  => ["(GMT+04:00) Abu Dhabi, Muscat", "Etc/GMT+4"],
         5  => ["(GMT+05:00) Yekaterinburg", "Etc/GMT+5"],
         6  => ["(GMT+06:00) Astana, Dhaka", "Etc/GMT+6"],
         7  => ["(GMT+07:00) Bangkok, Hanoi, Jakarta", "Asia/Bangkok"],
         8  => ["(GMT+08:00) Beijing, Chongqing, Hong Kong, Urumqi", "PRC"],
         9  => ["(GMT+09:00) Osaka, Sapporo, Tokyo", "Asia/Tokyo"],
        10  => ["(GMT+10:00) Canberra, Melbourne, Sydney", "Australia/Sydney"],
        11  => ["(GMT+11:00) Magadan, Solomon Is., New Caledonia", "Etc/GMT+11"],
        12  => ["(GMT+12:00) Fiji, Kamchatka, Marshall Is.", "Etc/GMT+12"]
    ];
}
?>

<div class="form-group">
    <label for="time_zone">Time Zone</label>
    <select name="time_zone" id="time_zone" class="form-control">
        <optgroup label="GMT -12:00 to -1:00">
        <?php
        foreach ($timezones as $offset => $tz) {
            if ($offset < 0) {
                $selected = ($offset == $current_zone) ? 'selected="selected"' : '';
                echo '<option value="' . $offset . '" ' . $selected . '>' . htmlspecialchars($tz[0]) . '</option>';
            }
        }
        ?>
        </optgroup>

        <optgroup label="GMT +0:00">
        <?php
        if (isset($timezones[0])) {
            $selected = (0 == $current_zone) ? 'selected="selected"' : '';
            echo '<option value="0" ' . $selected . '>' . htmlspecialchars($timezones[0][0]) . '</option>';
        }
        ?>
        </optgroup>

        <optgroup label="GMT +1:00 to +12:00">
        <?php
        foreach ($timezones as $offset => $tz) {
            if ($offset > 0) {
                $selected = ($offset == $current_zone) ? 'selected="selected"' : '';
                echo '<option value="' . $offset . '" ' . $selected . '>' . htmlspecialchars($tz[0]) . '</option>';
            }
        }
        ?>
        </optgroup>
    </select>
</div>
