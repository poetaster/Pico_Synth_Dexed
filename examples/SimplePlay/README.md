

cd /home/mwa/Arduino/libraries/Synth_Dexed/examples/SimplePlay
/home/mwa/bin/arduino-cli compile --fqbn rp2040:rp2040:olimex_pico2xl SimplePlay.ino
/home/mwa/bin/arduino-cli upload -p /dev/ttyACM0 --fqbn rp2040:rp2040:olimex_pico2xl SimplePlay.ino

