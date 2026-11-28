/* Synthetic complete-body split-alias ordering example. The marker body
 * is both parsed by the actual CASM CLI fixture and executed natively. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static uint16_t same_object_order(uint8_t *base, uint16_t index) {
    /* ORDER_BEGIN */
    uint8_t *cursor = base + index - 1;
    if (cursor <= base) {
        return 37;
    }
    return (uint16_t)-7901;
    /* ORDER_END */
}

static uint8_t object[65536], reference[65536];
static unsigned checks;
static void verify(uint16_t base, uint16_t index) {
    uint32_t sum=(uint32_t)base+index;
    /* Both C pointer arithmetic steps remain in the same array and
     * the resulting target offset has a representable predecessor. */
    assert(base>=2 && sum<=65535);
    assert(same_object_order(object+base,index)==(index<=1?37:0xE123));
    assert(memcmp(object,reference,sizeof object)==0);
    ++checks;
}
int main(void) {
    memset(object,0xA5,sizeof object);
    memcpy(reference,object,sizeof object);
    const uint16_t offsets[]={2,3,127,128,32767,32768,65534,65535};
    const uint16_t indices[]={0,1,2,127,32767,65533};
    for(unsigned a=0;a<sizeof offsets/sizeof offsets[0];++a)
        for(unsigned n=0;n<sizeof indices/sizeof indices[0];++n)
            if((uint32_t)offsets[a]+indices[n]<=65535)
                verify(offsets[a],indices[n]);
    uint32_t state=0x8b9169cdu;
    for(unsigned i=0;i<2048;++i) {
        state^=state<<13; state^=state>>17; state^=state<<5;
        uint16_t base=(uint16_t)(2+state%65534u);
        state^=state<<13; state^=state>>17; state^=state<<5;
        verify(base,(uint16_t)(state%(65536u-base)));
    }
    printf("    complete same-segment cursor order: %u native same-object branch/guard checks\n",checks);
    return 0;
}
