The purpose of this library is to take the below clock and sync it to an SMTP server. This uses ESPHome and Home Assisant to set the clock time and brightness.   

link to clock 
[affilate link on Amazon](https://www.amazon.com/dp/B0BDV6CD5H?tag=karlsstore-20)



yaml things for home assistant:


We need to use the esp-idf framework
The external component is the root folder name then the sub folder is the 
actual plugin
```
esp32:
  board: esp32-c3-devkitm-1
  framework:
    type: esp-idf

external_components:
  - source:
      type: local
      path: bitbang          # parent folder containing the leafre_clock/ directory
    components: [leafre_clock]
```


this configures the plugin, giving an inital value of 0 (full brightness) on boot
```
leafre_clock:
  id: my_clock          # give it an ID so lambdas can reference it
  clock_pin: GPIO6
  data_pin: GPIO7
  blank_frames: 0
  time_id: sntp_time
```

This exposed the brightness setting (value from 0-5) to home assistant
```
number:
  - platform: template
    name: "Clock Brightness"
    id: clock_brightness
    min_value: 0
    max_value: 5
    step: 1
    initial_value: 5
    optimistic: true
    restore_value: true
    set_action:
      - lambda: |-
          id(my_clock).set_blank_frames(5-(int)x);
```