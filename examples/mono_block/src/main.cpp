// OneOutput mono_block tests
//
// Verifies OneOutput components under the mono_block HAPI chain:
//   1. OutDef<ConsoleOut> — basic output, existing usage unchanged
//   2. OutputDevice adjacent injection — Part:O,OutputDevice still accessible
//   3. find<Q> on OutDef — locate component via TagIs through collapsed type
//   4. Custom component layered on top of ConsoleOut

// avr-libc has no libstdc++, so no <cassert>/<iostream>/<sstream> -- same
// swap HAPI's own examples/virt uses: streamFlow's Serial-backed cout, and
// a minimal Serial-reporting assert() (avr-libc has no assert() either).
// ConsoleOut itself is intentionally unavailable on every Arduino-framework
// target (see oneOutput.h's own include-guard comment: real output goes
// through oneMenu::SerialOut/UartOut, never std::cout) so there's no
// rdbuf()-style redirect to capture through either -- CaptureOut below
// buffers into a String instead, the same accumulate-then-inspect idiom
// OneMenu's WebSocketOut/WebOut already use (oneMenu/menu/IO/arduino/
// webSocketOut.h's _Part: put(char){_buf+=c;} etc.), not a new technique.
#ifdef __AVR__
  #include <streamFlow.h>
  using namespace StreamFlow;
  #define cout Serial
  // No #define endl "\n" here (unlike HAPI's own AVR examples): this file
  // never does `<< endl`, and oneOutput.h defines its own real endl()
  // function template (oneOutput::endl) that a same-named macro would
  // silently mangle.
  #define assert(cond) do { if(!(cond)) { Serial.println(F("ASSERT FAIL: " #cond)); while(1){} } } while(0)
#else
  #include <iostream>
  #include <sstream>
  #include <cassert>
  using namespace std;
#endif

#include <oneOutput/oneOutput.h>
#include <hapi/hapi.h>
using namespace oneOutput;
using namespace hapi;

#ifdef __AVR__
  // Free global, not a per-Part<O> static: OutDef<TestOut>'s actual O is
  // OutAPI<CRTP<OutDef<TestOut>>> (the chain's API terminal), not something
  // the test functions can name -- an inline-static member of Part<O> would
  // silently be a different, always-empty instantiation. A free String
  // sidesteps needing to name O at all.
  //
  // Test-only capture device: no library change needed, oneOutput.h's own
  // OutAPI (the chain terminal) already defaults every put()/nl() to a
  // no-op, so a component only needs to override what it wants to
  // intercept. OutputDevice<> is bound to the real Serial global (a named
  // object with real linkage, same requirement HAPI::Bits<Unit,data> has)
  // just to exercise the same tag-injection test 2 checks -- it's not
  // otherwise used since nothing here writes to Serial for real.
  inline String g_captureBuf;
  struct CaptureOut {
    template<typename O>
    struct Part : O, OutputDevice<decltype(Serial), Serial> {
      static void nl()               { g_captureBuf += '\n'; }
      static void put(char c)        { g_captureBuf += c; }
      static void put(const char* s) { g_captureBuf += s; }
      static void put(int n)         { g_captureBuf += String(n); }
    };
  };
  using TestOut = CaptureOut;
#else
  using TestOut = ConsoleOut;
#endif

// ─── Test 1: basic OutDef usage ──────────────────────────────────────────────

void test_basic_outdef() {
#ifdef __AVR__
  g_captureBuf = "";
  OutDef<TestOut> out;
  out << "hello";
  out.nl();
  out << 42;
  assert(g_captureBuf == "hello\n42");
#else
  // Capture cout via rdbuf redirect
  ostringstream buf;
  streambuf* old = cout.rdbuf(buf.rdbuf());

  OutDef<TestOut> out;
  out << "hello";
  out.nl();
  out << 42;

  cout.rdbuf(old);
  assert(buf.str() == "hello\n42");
#endif
  cout << "PASS test_basic_outdef\n";
}

// ─── Test 2: OutputDevice is accessible on the collapsed OutDef type ─────────
// OutputDevice<Out,out> is injected adjacent in StreamOut::Part<O> : O, OutputDevice.
// It lives on the Part, not on the outer ConsoleOut struct.

void test_output_device_accessible() {
  using Collapsed = OutDef<TestOut>;
  // OutputDevice injects IsOutputDevice and device into the collapsed type
  static_assert(Collapsed::IsOutputDevice::value, "OutputDevice tag should propagate to OutDef");
  (void)Collapsed::device;  // static ref to the bound output device
  cout << "PASS test_output_device_accessible\n";
}

// ─── Test 3: custom tag component works with find<Q> ─────────────────────────

struct PrefixTag {};

struct PrefixComp : PrefixTag {
  template<typename O>
  struct Part : O {
    using Base = O; using Base::Base;
    const char* prefix = "";
    template<typename T>
    void put(const T& v) { Base::put(prefix); Base::put(v); }
  };
};

void test_find_custom_component() {
#ifdef __AVR__
  g_captureBuf = "";
  OutDef<PrefixComp, TestOut> out;
  auto& pc = hapi::find<TagIs<PrefixTag>>(out);
  pc.prefix = ">> ";
  out << "msg";
  assert(g_captureBuf == ">> msg");
#else
  ostringstream buf;
  streambuf* old = cout.rdbuf(buf.rdbuf());

  OutDef<PrefixComp, TestOut> out;
  auto& pc = hapi::find<TagIs<PrefixTag>>(out);
  pc.prefix = ">> ";
  out << "msg";

  cout.rdbuf(old);
  assert(buf.str() == ">> msg");
#endif
  cout << "PASS test_find_custom_component\n";
}

// ─── Test 4: query detects tag in OutDef chain ────────────────────────────────

void test_query_tag() {
  static_assert(query<TagIs<PrefixTag>, OutDef<PrefixComp, TestOut>::Types>,
    "PrefixTag should be detectable in OutDef types");
  static_assert(!query<TagIs<PrefixTag>, OutDef<TestOut>::Types>,
    "PrefixTag should not appear without PrefixComp");
  cout << "PASS test_query_tag\n";
}

// ─────────────────────────────────────────────────────────────────────────────

#ifdef ARDUINO
  void setup() {
    Serial.begin(115200);
    while (!Serial);
    test_basic_outdef();
    test_output_device_accessible();
    test_find_custom_component();
    test_query_tag();
  }
  void loop() {}
#else
  int main() {
    test_basic_outdef();
    test_output_device_accessible();
    test_find_custom_component();
    test_query_tag();
    cout << "\nAll tests passed.\n";
    return 0;
  }
#endif
