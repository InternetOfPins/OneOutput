// #include <hapi/hapi.h>
#include <oneOutput/oneOutput.h>

#include <iostream>
using namespace std;
using oneOutput::OutDef;
using oneOutput::ConsoleOut;
using oneOutput::endl;

OutDef<ConsoleOut> out;

int main(){
  out<<"OneOut"<<endl;
  return 0;
}