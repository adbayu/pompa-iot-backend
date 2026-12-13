// Salin file ini menjadi secrets.h lalu isi SSID/password.
// secrets.h ada di .gitignore, jangan di-commit.
#pragma once

struct WifiCred { const char *ssid; const char *pass; };

static const WifiCred WIFI_CREDS[] = {
  {"SSID-LAPANGAN", "password-lapangan"},
  {"SSID-TESTING",  "password-testing"},
};
