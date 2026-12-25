#!/usr/bin/env bash
# Pet Island hub setup: creates the island AP + weather config.
# Run on the Raspberry Pi. Prompts for YOUR network names/passwords;
# nothing is hardcoded and config stays on the Pi (never commit it).
set -e
read -rp "Island Wi-Fi name [PetIsland]: " SSID
SSID=${SSID:-PetIsland}
read -rsp "Island password (8+ chars): " PSK; echo
read -rp "Upstream Wi-Fi for hourly weather (blank = no weather): " UP
LAT=0; LON=0
if [ -n "$UP" ]; then
  read -rp "Latitude: " LAT
  read -rp "Longitude: " LON
fi
sudo nmcli connection add type wifi ifname wlan0 con-name pet-island \
  autoconnect yes ssid "$SSID" 2>/dev/null || true
sudo nmcli connection modify pet-island \
  802-11-wireless.mode ap 802-11-wireless.band bg \
  802-11-wireless.channel 6 ipv4.method shared \
  ipv4.addresses 10.42.0.1/24 ipv6.method disabled \
  wifi-sec.key-mgmt wpa-psk wifi-sec.proto rsn \
  wifi-sec.pairwise ccmp wifi-sec.group ccmp wifi-sec.pmf disable \
  wifi-sec.psk "$PSK" connection.autoconnect-priority 10
mkdir -p ~/brain-data
cat > ~/brain-data/weather-config.json <<JSON
{"ssid": "$UP", "lat": $LAT, "lon": $LON}
JSON
echo "Island '$SSID' configured. Bring it up with:"
echo "  sudo nmcli connection up pet-island"
echo "(Do that over ethernet/SSH - wlan0 leaves your current Wi-Fi.)"
