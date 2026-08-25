/**
 * @file oneOut.h
 * @author Rui Azevedo (neu-rah) (ruihfazevedo@gmail.com)
 * @brief 
*/

#pragma once

#include <stdint.h>  // uint16_t (btWrite<Id>) -- used unconditionally below,
                      // not guaranteed transitively via <iostream> et al.
#include <hapi/hapi.h>

#if defined(__AVR__)
  #include <stdlib.h>   // itoa/utoa/ltoa/ultoa
#elif defined(ARDUINO)
  // No iostream on non-AVR Arduino-framework targets either (ESP32, STM32,
  // ...): embedded output goes through hardware Serial (oneMenu::SerialOut),
  // never ConsoleOut/std::cout, so this only exists to avoid pulling in
  // libstdc++'s iostream/locale static-init machinery for nothing — merely
  // *including* <iostream> costs real flash/RAM whether or not it's used
  // (measured on a real ESP32 Blink build: avoiding it here, combined with
  // OneMenu's matching guard, saves roughly 240KB flash / 7KB RAM — see
  // OneMenu/.RnD/mem.md for the breakdown).
  #include <stdlib.h>
#else
  #include <iostream>
#endif

namespace oneOutput {
  using hapi::APIOf;
  using hapi::CRTP;
  using hapi::SizeT;

  template<typename T> struct XY {T x;T y;};

  using Pos=XY<SizeT>;
  using Area=XY<SizeT>;

  template<typename Cfg=hapi::Nil>
  struct OutAPI:Cfg {
    using Config=Cfg;
    static constexpr void clear() {}
    static constexpr void nl() {}
    template<typename T> static constexpr void put(const T&) {}
    static constexpr void put(const char*, SizeT) {}
    template<typename T> static constexpr void flush() {}
    static constexpr void resume() {}
    [[nodiscard]] static constexpr Pos getPos() {return {0,0};}
    static constexpr void setPos(const Pos&) {}
    [[nodiscard]] static constexpr Area free() {return {1,1};}
    [[nodiscard]] static constexpr Pos org() {return {0,0};}
    template<typename Cor> static void setColors(Cor,Cor) {}
    // BT-record mirror hook; no-op default so an Out with no matching BtOut<Ble,Id>
    // costs nothing (see oneData::BTRec, oneOutput::BtOut).
    template<uint16_t Id,typename V> static constexpr void btWrite(const V&) {}
  };

  template<typename API,typename... OO> struct OutImpl;

  template<typename API,typename O,typename... OO>
  struct OutImpl<API,O,OO...>:APIOf<API,O,OO...>{
    using Base=APIOf<API,O,OO...>;
  };

  template<typename API>
  struct OutImpl<API>:APIOf<API>
    {using Base=APIOf<API>;};

  template<typename... OO>
  struct OutDef:OutImpl<OutAPI<CRTP<OutDef<OO...>>>,OO...>{};

  template<typename... OO,typename T>
  OutDef<OO...>& operator<<(OutDef<OO...>& out,const T& o) {out.put(o);return out;}

  template<typename... OO> 
  OutDef<OO...>& operator<<(OutDef<OO...>& out,OutDef<OO...>&(f)(OutDef<OO...>&))
    {f(out);return out;}

  template<typename... OO>
  OutDef<OO...>& endl (OutDef<OO...>& s) {s.nl();return s;}

  template<typename... OO>
  OutDef<OO...>& flush (OutDef<OO...>& s) {s.flush();return s;}

  /// @brief abstract output interface for runtime-polymorphic dispatch (virtual put/nl/setPos)
  struct IOut {
    virtual void setPos(const Pos&)=0;
    [[nodiscard]] virtual Pos getPos() const=0;
    virtual void put(const int)=0;
    virtual void put(const double)=0;
    virtual void put(const char)=0;
    virtual void put(const char*)=0;
    virtual void put(const char*,SizeT)=0;
    virtual void put(const char* const*)=0;
    virtual void put(const char* const*& str)=0;
  };

  template<typename... OO>
  struct IOutDef:IOut,OutImpl<OutAPI<CRTP<IOutDef<OO...>>>,OO...>{
    using Base=OutImpl<OutAPI<CRTP<IOutDef<OO...>>>,OO...>;
    // Deliberately virtual (runtime-polymorphic dispatch, via the IOut base
    // above) -- unlike OutDef<>, this is NOT an HLS synthesis target: no HLS
    // backend can synthesize a real vtable call -- Bambu segfaults on it
    // (see OneOutput/.RnD/hls/FINDINGS.md). No static_assert here --
    // std::is_polymorphic_v<IOutDef> on the injected class name hits
    // "incomplete type" this early in the class body (vtable/layout isn't
    // knowable until the definition closes), and the property can't
    // silently regress anyway: it's baked into the IOut base right above.
    [[nodiscard]] virtual Pos getPos() const override {return Base::getPos();}
    virtual void setPos(const Pos& p) override {Base::setPos(p);}
    virtual void put(const int n) override {Base::put(n);}
    virtual void put(const double n) override {Base::put(n);}
    virtual void put(const char c) override {Base::put(c);}
    virtual void put(const char* str) override {Base::put(str);}
    virtual void put(const char* str,SizeT n) override {Base::put(str,n);}
    virtual void put(const char* const* str) override {Base::put(str);}
    virtual void put(const char* const*& str) override {Base::put(str);}
  };

  /// @brief fan-out: broadcasts put/nl/flush to all outputs; query methods delegate to the first
  template<typename... OO>
  struct Outputs : OO... {
    using Types = hapi::Chain<OO...>;
    using First = typename hapi::Chain<OO...>::Head;

    template<typename T>
    void put(T v)                    { (static_cast<OO&>(*this).put(v),    ...); }
    void put(const char* s, SizeT n) { (static_cast<OO&>(*this).put(s,n),  ...); }
    void nl()                        { (static_cast<OO&>(*this).nl(),       ...); }
    void flush()                     { (static_cast<OO&>(*this).flush(),    ...); }
    void resume()                    { (static_cast<OO&>(*this).resume(),   ...); }
    void clear()                     { (static_cast<OO&>(*this).clear(),    ...); }
    void setPos(const Pos& p)        { (static_cast<OO&>(*this).setPos(p),  ...); }
    template<uint16_t Id,typename V>
    void btWrite(const V& v)         { (static_cast<OO&>(*this).template btWrite<Id>(v), ...); }
    [[nodiscard]] Pos  getPos() const { return static_cast<const First&>(*this).getPos(); }
    [[nodiscard]] Area free()   const { return static_cast<const First&>(*this).free();   }
    [[nodiscard]] Pos  org()    const { return static_cast<const First&>(*this).org();    }
  };

  /// @brief binds a static output device reference into the HAPI chain
  template<typename Out, Out& out>
  struct OutputDevice {
    using IsOutputDevice=std::true_type;
    static constexpr Out& device{out};
  };

  #if defined(__AVR__)
    /// @brief routes put/nl to a bare-metal IOP UART component (all-static type parameter)
    template<typename Uart>
    struct UartOut {
      template<typename O>
      struct Part : O {
        static void nl()                 { Uart::println(""); }
        static void put(char c)          { Uart::write((uint8_t)c); }
        static void put(const char* s)   { Uart::print(s); }
        static void put(int n)           { char b[12]; itoa(n,  b, 10); Uart::print(b); }
        static void put(unsigned int n)  { char b[12]; utoa(n,  b, 10); Uart::print(b); }
        static void put(long n)          { char b[12]; ltoa(n,  b, 10); Uart::print(b); }
        static void put(unsigned long n) { char b[12]; ultoa(n, b, 10); Uart::print(b); }
      };
    };
  #elif defined(ARDUINO)
    // ConsoleOut/StreamOut/DeviceOut intentionally unavailable here — see the
    // include guard above. Nothing currently references them on a non-AVR
    // Arduino-framework target (embedded output goes through
    // oneMenu::SerialOut instead); if a real use turns up, it can get its own
    // Uart-shaped component like UartOut above, not std::cout.
  #else
    /// @brief routes put/nl to a std::ostream reference (cout, cerr, file, stringstream)
    template<typename Out, Out& out>
    struct StreamOut {
      template<typename O>
      struct Part:O,OutputDevice<Out,out> {
        static constexpr void nl() {std::endl(out);}
        template<typename T> static constexpr void flush() {std::flush(out);}
        template<typename T> static constexpr void put(const char& o) {out.put(o);}
        template<typename T> static constexpr void put(const T& o) {out<<o;}
        static void put(const char* s, SizeT n) {out.write(s, n);}
      };
    };
    using ConsoleOut=StreamOut<decltype(std::cout),std::cout>;
    using DeviceOut=ConsoleOut;
  #endif

};//namespace oneOutput