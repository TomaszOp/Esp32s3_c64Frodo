#!/bin/sh
# Builds the PC test harness (Linux, g++ 13+): Frodo core + NAV/input/vkbd/lang from ../../frodo,
# hardware replaced by stubs (shim/, host_test.cpp). Output: ./frodo_host
# Usage:  ./build.sh   then   ./frodo_host "<script>" [emul1541 0/1]
set -e
cd "$(dirname "$0")"
rm -rf build && mkdir build
cp ../../frodo/* build/
cd build
rm -f main_ESP32.cpp wifi_ESP32.cpp lcd_ESP32.cpp audio_ESP32.cpp storage_ESP32.cpp main.cpp
# debug ops 'c' and 'i' read private CPU/CIA/VIC fields
sed -i 's/^private:/public:/; s/^protected:/public:/' CPUC64.h CIA.h VIC.h
g++ -std=gnu++20 -O2 -w -DFRODO_ESP32 -DPRECISE_CPU_CYCLES=1 -DPRECISE_CIA_CYCLES=1 -I../shim -I. *.cpp ../host_test.cpp -o ../frodo_host -lpthread
echo "OK: $(cd .. && pwd)/frodo_host"
