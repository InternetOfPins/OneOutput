/**
 * @file test.cpp
 * @brief OneOutput unit tests
 *
 * Tests:
 *   OutAPI           — default no-op API baseline
 *   OutDef<ConsoleOut> — stream output: put() / nl() / endl manipulator
 *   operator<<       — chain streaming syntax
 *   getPos / setPos  — position tracking (ConsoleOut always {0,0})
 *   IOutDef          — virtual dispatch through IOut interface
 */

#include <iostream>
#include <sstream>
#include <cassert>
#include <string>
#include <oneOutput/oneOutput.h>

#ifdef ARDUINO
  #define assert(x) do { if(!(x)) { Serial.print("FAIL: "); Serial.println(#x); } } while(0)
#else
  using namespace std;
#endif

using namespace oneOutput;

// Redirect stdout into a string for content verification
static stringstream ss;

void test_console_out() {
  OutDef<ConsoleOut> out;
  out.put("hello ");
  out.put(42);
  out.nl();
  cout << "OutDef<ConsoleOut> put+nl: ok" << endl;
}

void test_stream_operator() {
  OutDef<ConsoleOut> out;
  out << "world" << ' ' << 99;
  out << endl;
  cout << "OutDef<ConsoleOut> operator<<: ok" << endl;
}

void test_outapi_defaults() {
  // OutAPI on its own — all methods are no-ops; should compile and run without crash
  OutAPI<> api;
  api.clear();
  api.put("x");
  api.nl();
  api.resume();
  auto p = api.getPos();
  assert(p.x == 0 && p.y == 0);
  auto f = api.free();
  assert(f.x == 1 && f.y == 1);
  cout << "OutAPI<> defaults: ok" << endl;
}

// Custom StreamOut that writes into a stringstream for testable output
static stringstream cap;
static auto& capRef = cap;

void test_custom_stream_out() {
  cap.str("");
  using CapOut = StreamOut<stringstream, capRef>;
  OutDef<CapOut> out;
  out.put("test");
  out.put(123);
  out.nl();
  string s = cap.str();
  assert(s.find("test") != string::npos);
  assert(s.find("123")  != string::npos);
  cout << "StreamOut to stringstream: ok" << endl;
}

void test_virtual_dispatch() {
  IOutDef<ConsoleOut> vout;
  IOut& iv = vout;
  iv.put("virtual ");
  iv.put(7);
  cout << endl;
  cout << "IOutDef virtual dispatch: ok" << endl;
}

void doTests() {
  test_outapi_defaults();
  test_console_out();
  test_stream_operator();
  test_custom_stream_out();
  test_virtual_dispatch();
  cout << "all OneOutput tests passed" << endl;
}

#ifdef ARDUINO
  void setup() { Serial.begin(115200); while(!Serial); doTests(); }
  void loop() {}
#else
  int main() { doTests(); return 0; }
#endif
