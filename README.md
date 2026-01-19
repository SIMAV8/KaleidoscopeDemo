Waveshare ESP32-S3-Touch-AMOLED-1.75
Kaleidoscope demo
Brian McMullan, 2025
  
Arduino IDE Board:  "Waveshare ESP32-S3-Touch-AMOLED-1.8" (there isn't one for 1.75 version)
  Board Settings are important!
  USB CDC on Boot: Enabled
  USB DFU on Boot: Enabled
  Partition:       16M Flash (3MP APP/9.9MB FATFS)
  PSRAM:           Enabled  

  Libraries:       This project uses only stock libraries from within Arduino Library Manager
                   The waveshare demo used an older v 1.5.9, newer versions wouldn't compile

  Arduino_GFX_Library    (in Arduino IDE Library Manager, easiest to search for "moononournation", or "GFX Library for Arduino")
  1.5.9 came with demo;  1.6.0 works too
                         1.6.1 FIXED: fails to compile, ah, Arduino_GFX constructor takes one less parameter, the IPS parm
                               Update contructor removing IPS boolean.  
                         1.6.4 FIXED: fails to compile, but only because of colors (eg WHITE --> RGB565_WHITE).

  pin_config.h      from Original Waveshare demo, just include in project folder vs messing with library folder
  lv_conf.h         not using LVGL here, but same action - include in project folder
