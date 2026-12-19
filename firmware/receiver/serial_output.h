#pragma once
// Serial output: one CSV line per valid packet (read by MATLAB) and
// "#" lines with decoded status (ignored by MATLAB as data).
#include "frame.h"

void serial_header();
void serial_row(const Frame &f, float rssi, float snr);
void serial_status(const Frame &f);
