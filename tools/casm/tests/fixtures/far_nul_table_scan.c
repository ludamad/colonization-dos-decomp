// @casm nul-table-scan=repne df=clear scan-domain=readable-no-wrap pad=nop
uint8_t *cursor = string_table;
while (count != 0) {
    uint16_t budget = (uint16_t)-1;
    uint8_t byte;
    do {
        byte = cursor[0];
        ++cursor;
        --budget;
    } while (byte != 0 && budget != 0);
    if (byte != 0) { break; }
    --count;
}
return cursor;
