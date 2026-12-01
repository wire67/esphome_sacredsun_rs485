#pragma once
// Status / alarm / protection / fault flag decoding for the SacredSun (Tian BMS) response frame.
// Pure C++ (no ESPHome dependency) so it can be unit tested on a PC.
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

namespace esphome
{
  namespace sacredsun
  {
    static const uint8_t STATUS_BYTES = 10;

    enum FlagCategory : uint8_t
    {
      FLAG_ALARM = 0,      // early warning
      FLAG_PROTECTION = 1, // the BMS has acted (e.g. opened a MOSFET)
      FLAG_FAULT = 2,      // hardware / system failure
      FLAG_STATUS = 3,     // informational state (charging, MOS on, ...)
    };

    struct FlagDef
    {
      const char *type; // name used in YAML (binary_sensor `type:`)
      uint8_t byte;     // status byte index 0..9
      uint8_t mask;
      FlagCategory cat;
      const char *label; // human readable, used by the text sensors
    };

    // Bit map taken from the vendor tool (see README). Keep in sync with FLAGS in binary_sensor.py
    // (tools/check_flags.py verifies it).
    static const FlagDef FLAG_DEFS[] = {
        // byte 0 - spread
        {"cell_voltage_diff_alarm", 0, 0x01, FLAG_ALARM, "Cell voltage difference"},
        {"overvoltage_lockout", 0, 0x02, FLAG_PROTECTION, "Over-voltage protection locked out (10x)"},
        {"undervoltage_lockout", 0, 0x04, FLAG_PROTECTION, "Under-voltage protection locked out (10x)"},
        {"temp_diff_alarm", 0, 0x08, FLAG_ALARM, "Temperature difference"},
        {"sleeping", 0, 0x80, FLAG_STATUS, "Going to sleep"},
        // byte 1 - voltage
        {"cell_overvoltage_protect", 1, 0x01, FLAG_PROTECTION, "Cell over-voltage protection"},
        {"cell_undervoltage_protect", 1, 0x02, FLAG_PROTECTION, "Cell under-voltage protection"},
        {"pack_overvoltage_protect", 1, 0x04, FLAG_PROTECTION, "Pack over-voltage protection"},
        {"pack_undervoltage_protect", 1, 0x08, FLAG_PROTECTION, "Pack under-voltage protection"},
        {"cell_overvoltage_alarm", 1, 0x10, FLAG_ALARM, "Cell over-voltage alarm"},
        {"cell_undervoltage_alarm", 1, 0x20, FLAG_ALARM, "Cell under-voltage alarm"},
        {"pack_overvoltage_alarm", 1, 0x40, FLAG_ALARM, "Pack over-voltage alarm"},
        {"pack_undervoltage_alarm", 1, 0x80, FLAG_ALARM, "Pack under-voltage alarm"},
        // byte 2 - current
        {"overcurrent_lockout", 2, 0x01, FLAG_PROTECTION, "Over-current locked out (10x)"},
        {"reverse_connection_protect", 2, 0x02, FLAG_PROTECTION, "Reverse connection protection"},
        {"current_scale_x10", 2, 0x04, FLAG_STATUS, "Current shown with 1 decimal"},
        {"current_limit_on", 2, 0x08, FLAG_STATUS, "Current limit on"},
        // byte 3 - charge/discharge state and current protection
        {"charging", 3, 0x01, FLAG_STATUS, "Charging"},
        {"discharging", 3, 0x02, FLAG_STATUS, "Discharging"},
        {"charge_overcurrent_protect", 3, 0x04, FLAG_PROTECTION, "Charge over-current protection"},
        {"short_circuit_protect", 3, 0x08, FLAG_PROTECTION, "Short circuit protection"},
        {"discharge_overcurrent1_protect", 3, 0x10, FLAG_PROTECTION, "Discharge over-current 1 protection"},
        {"discharge_overcurrent2_protect", 3, 0x20, FLAG_PROTECTION, "Discharge over-current 2 protection"},
        {"charge_overcurrent_alarm", 3, 0x40, FLAG_ALARM, "Charge over-current alarm"},
        {"discharge_overcurrent_alarm", 3, 0x80, FLAG_ALARM, "Discharge over-current alarm"},
        // byte 4 - temperature alarms
        {"charge_overtemp_alarm", 4, 0x01, FLAG_ALARM, "Charge over-temperature alarm"},
        {"charge_undertemp_alarm", 4, 0x02, FLAG_ALARM, "Charge under-temperature alarm"},
        {"discharge_overtemp_alarm", 4, 0x04, FLAG_ALARM, "Discharge over-temperature alarm"},
        {"discharge_undertemp_alarm", 4, 0x08, FLAG_ALARM, "Discharge under-temperature alarm"},
        {"ambient_overtemp_alarm", 4, 0x10, FLAG_ALARM, "Ambient over-temperature alarm"},
        {"ambient_undertemp_alarm", 4, 0x20, FLAG_ALARM, "Ambient under-temperature alarm"},
        {"mos_overtemp_alarm", 4, 0x40, FLAG_ALARM, "MOS over-temperature alarm"},
        {"mos_undertemp_alarm", 4, 0x80, FLAG_ALARM, "MOS under-temperature alarm"},
        // byte 5 - temperature protections
        {"charge_overtemp_protect", 5, 0x01, FLAG_PROTECTION, "Charge over-temperature protection"},
        {"charge_undertemp_protect", 5, 0x02, FLAG_PROTECTION, "Charge under-temperature protection"},
        {"discharge_overtemp_protect", 5, 0x04, FLAG_PROTECTION, "Discharge over-temperature protection"},
        {"discharge_undertemp_protect", 5, 0x08, FLAG_PROTECTION, "Discharge under-temperature protection"},
        {"ambient_overtemp_protect", 5, 0x10, FLAG_PROTECTION, "Ambient over-temperature protection"},
        {"ambient_undertemp_protect", 5, 0x20, FLAG_PROTECTION, "Ambient under-temperature protection"},
        {"mos_overtemp_protect", 5, 0x40, FLAG_PROTECTION, "MOS over-temperature protection"},
        {"mos_undertemp_protect", 5, 0x80, FLAG_PROTECTION, "MOS under-temperature protection"},
        // byte 6 - hardware faults
        {"mos_overtemp_fault", 6, 0x01, FLAG_PROTECTION, "MOS over-temperature protection (byte 6)"},
        {"heating_film_fault", 6, 0x02, FLAG_FAULT, "Heating film damaged"},
        {"current_limit_board_fault", 6, 0x04, FLAG_FAULT, "Current limiting board damaged"},
        {"sampling_fault", 6, 0x08, FLAG_FAULT, "Sampling failure"},
        {"cell_fault", 6, 0x10, FLAG_FAULT, "Battery (cell) failure"},
        {"ntc_fault", 6, 0x20, FLAG_FAULT, "NTC failure"},
        {"charge_mos_fault", 6, 0x40, FLAG_FAULT, "Charge MOS failure"},
        {"discharge_mos_fault", 6, 0x80, FLAG_FAULT, "Discharge MOS failure"},
        // byte 7 - system
        {"system_power_on", 7, 0x01, FLAG_STATUS, "System power on"},
        {"charge_fet_damage", 7, 0x02, FLAG_FAULT, "Charge FET damage alarm"},
        {"sd_card_fault", 7, 0x04, FLAG_FAULT, "External SD card failure"},
        {"spi_fault", 7, 0x08, FLAG_FAULT, "SPI communication failure"},
        {"eeprom_fault", 7, 0x10, FLAG_FAULT, "EEPROM failure"},
        {"led_alarm_enabled", 7, 0x20, FLAG_STATUS, "LED alarm enabled"},
        {"buzzer_alarm_enabled", 7, 0x40, FLAG_STATUS, "Buzzer alarm enabled"},
        {"low_battery_alarm", 7, 0x80, FLAG_ALARM, "Low battery alarm"},
        // byte 8 - state
        {"full", 8, 0x01, FLAG_STATUS, "Fully charged"},
        {"ac_in", 8, 0x02, FLAG_STATUS, "AC in present"},
        {"pack_powered", 8, 0x04, FLAG_STATUS, "Pack powered"},
        {"led_on", 8, 0x08, FLAG_STATUS, "LED alarm on"},
        {"buzzer_on", 8, 0x10, FLAG_STATUS, "Buzzer on"},
        {"afe_fault", 8, 0x20, FLAG_FAULT, "AFE chip failure"},
        // byte 9 - MOSFET state
        {"charge_mos_on", 9, 0x01, FLAG_STATUS, "Charge MOS on"},
        {"discharge_mos_on", 9, 0x02, FLAG_STATUS, "Discharge MOS on"},
        {"discharge_mos_failure_state", 9, 0x04, FLAG_FAULT, "Discharge MOS failure (state byte)"},
        {"charge_mos_failure_state", 9, 0x08, FLAG_FAULT, "Charge MOS failure (state byte)"},
        {"heating_on", 9, 0x40, FLAG_STATUS, "Heating film on"},
        {"non_constant_current", 9, 0x80, FLAG_STATUS, "Non-constant current state"},
    };
    static const size_t FLAG_DEF_COUNT = sizeof(FLAG_DEFS) / sizeof(FLAG_DEFS[0]);

    inline const FlagDef *find_flag(const char *type)
    {
      for (size_t i = 0; i < FLAG_DEF_COUNT; i++)
        if (strcmp(FLAG_DEFS[i].type, type) == 0)
          return &FLAG_DEFS[i];
      return nullptr;
    }

    inline bool flag_is_set(const uint8_t *st, const FlagDef &d) { return (st[d.byte] & d.mask) != 0; }

    inline bool category_any(const uint8_t *st, FlagCategory cat)
    {
      for (size_t i = 0; i < FLAG_DEF_COUNT; i++)
        if (FLAG_DEFS[i].cat == cat && flag_is_set(st, FLAG_DEFS[i]))
          return true;
      return false;
    }

    // "none" or "label, label, ..." (truncated to fit a Home Assistant state, max 255 chars)
    inline std::string category_summary(const uint8_t *st, FlagCategory cat)
    {
      std::string out;
      for (size_t i = 0; i < FLAG_DEF_COUNT; i++)
      {
        if (FLAG_DEFS[i].cat != cat || !flag_is_set(st, FLAG_DEFS[i]))
          continue;
        if (!out.empty())
          out += ", ";
        out += FLAG_DEFS[i].label;
      }
      if (out.empty())
        return "none";
      if (out.size() > 250)
      {
        out.resize(247);
        out += "...";
      }
      return out;
    }

    inline int hex_nibble(char c)
    {
      if (c >= '0' && c <= '9')
        return c - '0';
      if (c >= 'A' && c <= 'F')
        return c - 'A' + 10;
      if (c >= 'a' && c <= 'f')
        return c - 'a' + 10;
      return -1;
    }

    // Locate and decode the 10 status bytes in an ASCII response frame (index 0 is the '~').
    // The vendor tool finds the block from the cell and temperature counts:
    //   temps  at 37 + 4*cells, status byte 0 at 65 + 4*cells + 4*temps (141 for 15 cells / 4 temps).
    // Returns false (and leaves out[] untouched) if the frame does not look sane.
    inline bool parse_status_bytes(const char *frame, size_t frame_len, uint8_t out[STATUS_BYTES])
    {
      const size_t END_MARK = 207; // "D4" ending, never part of the data
      if (frame_len < END_MARK + 2)
        return false;
      int h = hex_nibble(frame[23]), l = hex_nibble(frame[24]);
      if (h < 0 || l < 0)
        return false;
      size_t cells = (h << 4) | l;
      if (cells == 0 || cells > 32)
        return false;
      size_t temps_idx = 37 + 4 * cells;
      if (temps_idx + 2 > END_MARK)
        return false;
      h = hex_nibble(frame[temps_idx]);
      l = hex_nibble(frame[temps_idx + 1]);
      if (h < 0 || l < 0)
        return false;
      size_t temps = (h << 4) | l;
      size_t off = 65 + 4 * cells + 4 * temps;
      if (temps > 16 || off + 2 * STATUS_BYTES > END_MARK)
        return false;
      uint8_t tmp[STATUS_BYTES];
      for (uint8_t b = 0; b < STATUS_BYTES; b++)
      {
        h = hex_nibble(frame[off + 2 * b]);
        l = hex_nibble(frame[off + 2 * b + 1]);
        if (h < 0 || l < 0)
          return false;
        tmp[b] = (h << 4) | l;
      }
      memcpy(out, tmp, STATUS_BYTES);
      return true;
    }
  } // namespace sacredsun
} // namespace esphome
