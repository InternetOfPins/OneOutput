#pragma once
#include <stdint.h>
#include <string.h>
#ifdef __AVR__
  #include <hapi/platform/avr/avr_std.h>  // no <type_traits> on AVR, even under Arduino
#else
  #include <type_traits>
#endif
#include "oneOutput/oneOutput.h"

// BtOut<Ble,Id>: another output-format leaf, same shape as UartOut/StreamOut in
// oneOutput.h. Ble is duck-typed (any type exposing char_write/char_read/char_written
// by id, see oneBus::BleAPI), not required to be oneBus-specific.
//
// Two independent write paths onto the same characteristic id, for the two record
// granularities (see project_bt_menu_output memory):
//  - btWrite<Id>(v): per-field direct path, called by oneData::BTRec on every
//    print()/printItem(). Raw binary (GATT's usual encoding) — trivially-copyable
//    values go out byte-for-byte, const char* goes out as its bytes up to strlen().
//  - put()/nl()/flush(): whole-subtree text-accumulation path (matches
//    UartOut/StreamOut/WebOut's shape) for the coarser per-submenu/per-tree option —
//    accumulates a rendered text blob, flushed as one characteristic write.
//
// This is only the output leaf. Deciding *which* fields'/subtrees' render passes
// reach a given BtOut<Ble,Id> is done upstream (oneData::BTRec's Id for the per-field
// path; placement in the Out chain for the per-tree path) — not addressed here.

namespace oneOutput {

  template<typename Ble, uint16_t Id, SizeT BufSz = 20>
  struct BtOut {
    template<typename O>
    struct Part : O {
      inline static char  _buf[BufSz]{};
      inline static SizeT _len{0};

      static void put(char c)                 { if (_len < BufSz) _buf[_len++] = c; }
      static void put(const char* s)           { while (*s) put(*s++); }
      static void put(const char* s, SizeT n)  { for (SizeT i = 0; i < n && s[i]; i++) put(s[i]); }
      static constexpr void nl()               {} // one record = one accumulated value, no lines
      static void clear()                      { _len = 0; O::clear(); }
      static void flush() {
        Ble::char_write(Id, reinterpret_cast<const uint8_t*>(_buf), (uint8_t)_len);
        _len = 0;
        O::flush();
      }
      static void resume()                     { flush(); O::resume(); }
      static constexpr void setPos(const Pos&) {}
      static constexpr SizeT charWidth()       { return 1; }
      static constexpr SizeT lineSpacing()     { return 1; }

      template<uint16_t FieldId,typename V>
      static void btWrite(const V& v) {
        if constexpr (FieldId == Id) {
          if constexpr (std::is_same_v<V,const char*> || std::is_same_v<V,char*>)
            Ble::char_write(Id, reinterpret_cast<const uint8_t*>(v), (uint8_t)strlen(v));
          else {
            static_assert(std::is_trivially_copyable_v<V>,
              "btWrite needs a trivially-copyable value or const char*");
            Ble::char_write(Id, reinterpret_cast<const uint8_t*>(&v), (uint8_t)sizeof(V));
          }
        } else O::template btWrite<FieldId>(v);
      }
    };
  };

} // oneOutput
