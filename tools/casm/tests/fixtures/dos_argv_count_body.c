// @casm argv-count=cursor df=clear scan-domain=terminated-nonvolatile
argc_or_vector_bytes = 1;
uint16_t cursor = 0x0081;
dos_set_ds(dos_ds_load16(0x27B2));
uint8_t ch;
uint16_t done = 0;
while (done == 0) {
    do {
        ch = dos_ds_load8(cursor);
        ++cursor;
    } while (ch == ' ' || ch == '\t');
    if (ch == '\r' || ch == '\0') break;
    ++argc_or_vector_bytes;
    --cursor;
    uint16_t quoted = 0;
    while (1 != 0) {
        ch = dos_ds_load8(cursor);
        ++cursor;
        if (quoted == 0 && (ch == ' ' || ch == '\t')) break;
        if (ch == '\r' || ch == '\0') {
            done = 1;
            break;
        }
        if (ch == '"') {
            quoted ^= 1;
            continue;
        }
        if (ch == '\\') {
            uint16_t run = 0;
            do {
                ++run;
                ch = dos_ds_load8(cursor);
                ++cursor;
            } while (ch == '\\');
            if (ch != '"') {
                byte_count += run;
                --cursor;
                continue;
            }
            byte_count += (run >> 1) + (run & 1);
            if ((run & 1) == 0) { quoted ^= 1; }
            continue;
        }
        ++byte_count;
    }
}
