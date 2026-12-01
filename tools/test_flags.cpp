// g++ -std=c++11 -I../components/sacredsun_rs485 test_flags.cpp -o test_flags && ./test_flags
#include "sacredsun_flags.h"
#include <cassert>
#include <cstdio>
using namespace esphome::sacredsun;


int main()
{
  // Build the 211 char frame from the README capture (rows joined) and check the idle decode
  static const char *rows[] = {"~22014A0020C2002", "01C138A0F0D070D0", "70D070D070D080D0", "70D070D070D070D0",
                               "70D070D070D070D0", "70D0701360136013", "6040140013601360", "1360000000000640",
                               "1275C205B0026000", "0000000000000102", "3000000000000000", "0000000000000000",
                               "000000000000000D", "6B8."};
  std::string f;
  for (auto r : rows)
    f += r;
  f[f.size() - 1] = '\r';
  assert(f.size() == 212 - 1 + 0 || f.size() == 211 || f.size() == 212);
  printf("frame len %zu\n", f.size());
  uint8_t st[STATUS_BYTES] = {0xFF};
  bool ok = parse_status_bytes(f.c_str(), f.size(), st);
  assert(ok);
  const uint8_t expect[STATUS_BYTES] = {0, 0, 0, 0, 0, 0, 0, 0, 0x10, 0x23};
  assert(memcmp(st, expect, STATUS_BYTES) == 0);
  assert(!category_any(st, FLAG_ALARM) && !category_any(st, FLAG_PROTECTION) && !category_any(st, FLAG_FAULT));
  assert(category_summary(st, FLAG_ALARM) == "none");
  assert(flag_is_set(st, *find_flag("charge_mos_on")) && flag_is_set(st, *find_flag("discharge_mos_on")));
  assert(flag_is_set(st, *find_flag("buzzer_on")));
  assert(!flag_is_set(st, *find_flag("charging")));

  // Synthetic: cell under-voltage alarm (byte1 0x20) + discharge OC1 protection (byte3 0x10)
  std::string g = f;
  g[143] = '2'; g[144] = '0';  // byte 1 at off 141+2
  g[147] = '1'; g[148] = '0';  // byte 3
  assert(parse_status_bytes(g.c_str(), g.size(), st));
  assert(st[1] == 0x20 && st[3] == 0x10);
  assert(category_summary(st, FLAG_ALARM) == "Cell under-voltage alarm");
  assert(category_summary(st, FLAG_PROTECTION) == "Discharge over-current 1 protection");
  assert(category_any(st, FLAG_ALARM) && category_any(st, FLAG_PROTECTION) && !category_any(st, FLAG_FAULT));

  // Bad inputs
  std::string b = f;
  b[141] = 'Z';
  assert(!parse_status_bytes(b.c_str(), b.size(), st));
  assert(st[1] == 0x20); // untouched on failure
  b = f; b[23] = '0'; b[24] = '0';
  assert(!parse_status_bytes(b.c_str(), b.size(), st));
  assert(!parse_status_bytes(f.c_str(), 100, st));

  // table sanity: unique names, no duplicate (byte,mask)
  for (size_t i = 0; i < FLAG_DEF_COUNT; i++)
    for (size_t j = i + 1; j < FLAG_DEF_COUNT; j++)
    {
      assert(strcmp(FLAG_DEFS[i].type, FLAG_DEFS[j].type) != 0);
      assert(!(FLAG_DEFS[i].byte == FLAG_DEFS[j].byte && FLAG_DEFS[i].mask == FLAG_DEFS[j].mask));
    }
  printf("OK (%zu flags)\n", FLAG_DEF_COUNT);
  return 0;
}
