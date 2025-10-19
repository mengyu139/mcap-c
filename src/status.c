#include "status.h"

Status StatusStruct_default(void) {
  return (Status){
      .code = Success,
  };
}


bool Status_ok(Status status){
  return status.code == Success;
}
