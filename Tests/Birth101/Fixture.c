// Arrange a one-tick life and simultaneous slot reuse in a disposable copy.
// Birth, record delivery and removal still use the real native step.
#include <assert.h>
#include "../../LumenCore/LumenCore.c"

void birth101_arrange(void *data){
    LLContext *ctx=data;
    assert(ctx->state.n==30&&ctx->state.tick==0);
    ctx->state.life[29].breed=0;
    ctx->state.life[29].energy=140;
    ctx->state.life[5].ageLimit=0;
}

void birth101_expire(void *data){
    LLContext *ctx=data;
    assert(ctx->state.tick==1&&ctx->state.life[5].id==31);
    ctx->state.life[5].ageLimit=0;
}
