#pragma once

#include <Mesh.h>
#include <helpers/SensorManager.h>
#include <helpers/sensors/LocationProvider.h>

class EnvironmentSensorManager : public SensorManager {
protected:
  static const int MAX_ACTIVE_SENSORS = 16;

  // Query function pointer + sub-channel index (for multi-channel sensors like INA3221).
  // Sub-channel is 0 for all single-output sensors.
  struct ActiveSensor {
    void    (*query)(uint8_t channel, uint8_t sub_channel, CayenneLPP& telemetry);
    uint8_t   sub_channel;
  };

  ActiveSensor _active_sensors[MAX_ACTIVE_SENSORS];
  int          _active_sensor_count = 0;
  uint8_t      next_available_channel = TELEM_CHANNEL_SELF + 1;

  bool     gps_detected = false;
  bool     gps_active = false;
  uint32_t gps_update_interval_sec = 1;
  uint32_t gps_cycle_sec = 0;          // duty-cycle: seconds GPS sleeps between fixes (0 = always on)
  uint32_t gps_fix_timeout_sec = 120;  // duty-cycle: max seconds to wait for a fix per wake
  bool     gps_duty_sleeping = false;
  unsigned long gps_duty_next_wake = 0;
  unsigned long gps_duty_deadline = 0;
  unsigned long gps_wake_time = 0;     // millis() of the last GPS power-up
  unsigned long last_fix_update = 0;   // millis() of the most recent stored fix

  #if ENV_INCLUDE_GPS
  LocationProvider* _location;
  void start_gps();
  void stop_gps();
  void gps_hw_wake();
  void gps_hw_sleep();
  void initBasicGPS();
  #ifdef RAK_BOARD
  void rakGPSInit();
  bool gpsIsAwake(uint8_t ioPin);
  #endif
  #endif

public:
  #if ENV_INCLUDE_GPS
  EnvironmentSensorManager(LocationProvider &location): _location(&location){};
  LocationProvider* getLocationProvider() { return _location; }
  bool requestGpsFix();   // wake the GPS now if duty-sleeping; false if GPS disabled
  bool hasFixSince(unsigned long t) const {   // was a fix stored at/after time t?
    return last_fix_update != 0 && (long)(last_fix_update - t) >= 0;
  }
  #else
  EnvironmentSensorManager(){};
  #endif
  bool begin() override;
  bool querySensors(uint8_t requester_permissions, CayenneLPP& telemetry) override;
  #if ENV_INCLUDE_GPS || defined(ENV_INCLUDE_BME680_BSEC)
  void loop() override;
  #endif
  int getNumSettings() const override;
  const char* getSettingName(int i) const override;
  const char* getSettingValue(int i) const override;
  bool setSettingValue(const char* name, const char* value) override;
};
