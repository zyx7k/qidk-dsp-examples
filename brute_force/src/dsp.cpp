#include "dsp_rpc.h"

AEEResult dsp_rpc_open(const char* uri, remote_handle64* h) {
  *h = 0x00DEAD00;
  return 0;
}

AEEResult dsp_rpc_close(remote_handle64 h) { return 0; }
