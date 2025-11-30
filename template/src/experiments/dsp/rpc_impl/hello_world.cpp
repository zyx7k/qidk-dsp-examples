#include <iostream>

#include "dsp_rpc.h"

AEEResult dsp_rpc_hello_world(remote_handle64 _h) {
  std::cout << "Hello, world!" << std::endl;
  return AEE_SUCCESS;
}
