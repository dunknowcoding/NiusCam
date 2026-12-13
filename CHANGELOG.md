# Changelog

## 0.3.0

Add an ID-checked XIAO ESP32-S3 Sense OV5640 profile and improve DVP diagnostics. Preserve the previous JPEG on staged replacement failure.

## 0.2.0

- Add verified OV5640 fixed-focus module profiles for ESP32-S3-CAM and
  AI-Thinker ESP32-CAM.
- Add optional OV5640 QSXGA direct-to-PSRAM DMA on ESP32-S3 with activation
  validation and clean staged-mode restoration.
- Add optional OV5640 autofocus control for electrically compatible DVP
  modules.
- Add OV2640 automatic low-light frame-rate controls based on documented sensor
  timing.
- Add module optical metadata and clearer DVP/MIPI compatibility guidance.
- Add serial frame export, transfer progress reporting, expanded installation,
  configuration, hardware, and troubleshooting documentation.

## 0.1.0

- Initial Arduino library release with typed camera ownership and controls,
  board profiles, storage, HTTP/MJPEG, UDP framing, examples, and documentation.
