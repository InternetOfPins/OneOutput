// OneOutput mono_block tests
//
// Verifies OneOutput components under the mono_block HAPI chain:
//   1. OutDef<ConsoleOut> — basic output, existing usage unchanged
//   2. OutputDevice adjacent injection — Part:O,OutputDevice still accessible
//   3. find<Q> on OutDef — locate component via TagIs through collapsed type
//   4. Custom component layered on top of ConsoleOut

#include <iostream>
#include <sstream>
#include <cassert>
using namespace std;

#include <oneOutput/oneOutput.h>
#include <hapi/hapi.h>
using namespace oneOutput;
using namespace hapi;

// ─── Test 1: basic OutDef usage ──────────────────────────────────────────────

void test_basic_outdef() {
  // Capture cout via rdbuf redirect
  ostringstream buf;
  streambuf* old = cout.rdbuf(buf.rdbuf());

  OutDef<ConsoleOut> out;
  out << "hello";
  out.nl();
  out << 42;

  cout.rdbuf(old);
  assert(buf.str() == "hello\n42");
  cout << "PASS test_basic_outdef\n";
}

// ─── Test 2: OutputDevice is accessible on the collapsed OutDef type ─────────
// OutputDevice<Out,out> is injected adjacent in StreamOut::Part<O> : O, OutputDevice.
// It lives on the Part, not on the outer ConsoleOut struct.

void test_output_device_accessible() {
  using Collapsed = OutDef<ConsoleOut>;
  // OutputDevice injects IsOutputDevice and device into the collapsed type
  static_assert(Collapsed::IsOutputDevice::value, "OutputDevice tag should propagate to OutDef");
  (void)Collapsed::device;  // static ref to std::cout
  cout << "PASS test_output_device_accessible\n";
}

// ─── Test 3: custom tag component works with find<Q> ─────────────────────────

struct PrefixTag {};

struct PrefixComp : PrefixTag {
  template<typename O>
  struct Part : O {
    using Base = O; using Base::Base;
    string prefix{};
    template<typename T>
    void put(const T& v) { Base::put(prefix); Base::put(v); }
  };
};

void test_find_custom_component() {
  ostringstream buf;
  streambuf* old = cout.rdbuf(buf.rdbuf());

  OutDef<PrefixComp, ConsoleOut> out;
  auto& pc = hapi::find<TagIs<PrefixTag>>(out);
  pc.prefix = ">> ";
  out << "msg";

  cout.rdbuf(old);
  assert(buf.str() == ">> msg");
  cout << "PASS test_find_custom_component\n";
}

// ─── Test 4: query detects tag in OutDef chain ────────────────────────────────

void test_query_tag() {
  static_assert(query<TagIs<PrefixTag>, OutDef<PrefixComp, ConsoleOut>::Types>,
    "PrefixTag should be detectable in OutDef types");
  static_assert(!query<TagIs<PrefixTag>, OutDef<ConsoleOut>::Types>,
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
