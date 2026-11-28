/* Synthetic ordinary C examples for the semantic adapter, unrelated to any
 * application routine. The markers keep the parsed fragments and native
 * executed statements identical. */
#include <stdint.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>

static void write_pair(uint8_t *base, uint16_t index) {
    /* ADAPTER_WRITE_BEGIN */
    uint8_t *cursor = base + index + 1;
    cursor[0] = 17;
    cursor[1] = 255;
    /* ADAPTER_WRITE_END */
}

static int compare_cursor(uint8_t *base, uint16_t index) {
    /* ADAPTER_ORDER_BEGIN */
    uint8_t *cursor = base + index - 1;
    if (cursor <= base) goto at_or_before;
    /* ADAPTER_ORDER_END */
    return 0;
at_or_before:
    return 1;
}

static uint8_t memory[65536], expected[65536];
static unsigned checks;
static void verify(uint16_t base, uint16_t index) {
    uint32_t offset=(uint32_t)base+index;
    /* Intermediate and final pointers stay in one array; the target
     * predecessor for the comparison is also representable. */
    assert(base>=2 && offset+2<sizeof memory);
    memset(memory,0xa5,sizeof memory);
    memset(expected,0xa5,sizeof expected);
    write_pair(memory+base,index);
    expected[offset+1]=17;
    expected[offset+2]=255;
    assert(memcmp(memory,expected,sizeof memory)==0);
    assert(compare_cursor(memory+base,index)==(index<=1));
    ++checks;
}
int main(void) {
    const uint16_t offsets[]={2,3,127,32767,32768,65533};
    const uint16_t indices[]={0,1,2,127,32767,65531};
    for(unsigned a=0;a<sizeof offsets/sizeof offsets[0];++a)
        for(unsigned n=0;n<sizeof indices/sizeof indices[0];++n)
            if((uint32_t)offsets[a]+indices[n]+2<sizeof memory)
                verify(offsets[a],indices[n]);
    uint32_t state=0xa11cf716u;
    for(unsigned i=0;i<1024;++i) {
        state^=state<<13; state^=state>>17; state^=state<<5;
        uint16_t base=(uint16_t)(2+state%65532u);
        state^=state<<13; state^=state>>17; state^=state<<5;
        verify(base,(uint16_t)(state%(65534u-base)));
    }
    printf("    same-segment cursor adapter native examples: %u stores, branch and guard checks\n",checks);
    return 0;
}
