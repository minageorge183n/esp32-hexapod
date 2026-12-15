#include <Arduino.h>
//==============================================================================
// Lynxmotion Phoenix hexapod - ESP32-S3 (N16R8) + 2x PCA9685 + browser control
//
// Based on Phoenix 3.1 by Jeroen Janssen (Xan), Kurt Eckhardt (KurtE),
// Lex van Teeffelen (Lexons) and misbah najh.
//
// Arduino IDE settings (ESP32 core 3.x):
//   Board:            ESP32S3 Dev Module
//   Flash Size:       16MB (128Mb)
//   PSRAM:            OPI PSRAM
//   USB CDC On Boot:  Enabled      (so Serial prints reach the USB port)
//   Partition Scheme: 16MB Flash (any layout with an app slot is fine)
// Libraries: ESP32Async "ESPAsyncWebServer" + "AsyncTCP"
//==============================================================================

#define DEFINE_HEX_GLOBALS
#include <Arduino.h>

#include "Hex_Cfg.h"
#include "Phoenix.h"
#include "Phoenix_Input_Web.h"
#include "Phoenix_Driver_PCA9685.h"
#include "Phoenix_Code.h"
