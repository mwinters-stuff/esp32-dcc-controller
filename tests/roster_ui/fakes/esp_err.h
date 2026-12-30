#pragma once
using esp_err_t = int;
inline const char *esp_err_to_name(esp_err_t) { return "fake error"; }
