// @casm argv-copy=cursor df=clear copy-domain=terminated-nonvolatile-disjoint destination-segment=ss
uint8_t ch;
do {
    ch = dos_ds_load8(source_offset);
    ++source_offset;
    dos_es_store8(argc_or_vector_bytes, ch);
    ++argc_or_vector_bytes;
} while (ch != '\0');
dos_set_ds(dos_ss_load16(0x27B2));
source_offset = 0x0081;
uint16_t done = 0;
while (done == 0) {
    do {
        ch = dos_ds_load8(source_offset);
        ++source_offset;
    } while (ch == ' ' || ch == '\t');
    if (ch == '\r' || ch == '\0') break;
    dos_ss_store16(vector_offset, argc_or_vector_bytes);
    vector_offset += 2;
    --source_offset;
    uint16_t quoted = 0;
    while (1 != 0) {
        ch = dos_ds_load8(source_offset);
        ++source_offset;
        if (quoted == 0 && (ch == ' ' || ch == '\t')) {
            dos_es_store8(argc_or_vector_bytes, 0);
            ++argc_or_vector_bytes;
            break;
        }
        if (ch == '\r' || ch == '\0') {
            dos_es_store8(argc_or_vector_bytes, 0);
            ++argc_or_vector_bytes;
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
                ch = dos_ds_load8(source_offset);
                ++source_offset;
            } while (ch == '\\');
            if (ch != '"') {
                while (run != 0) {
                    dos_es_store8(argc_or_vector_bytes, '\\');
                    ++argc_or_vector_bytes;
                    --run;
                }
                --source_offset;
                continue;
            }
            uint16_t odd = run & 1;
            run >>= 1;
            while (run != 0) {
                dos_es_store8(argc_or_vector_bytes, '\\');
                ++argc_or_vector_bytes;
                --run;
            }
            if (odd == 0) {
                quoted ^= 1;
            } else {
                dos_es_store8(argc_or_vector_bytes, '"');
                ++argc_or_vector_bytes;
            }
            continue;
        }
        dos_es_store8(argc_or_vector_bytes, ch);
        ++argc_or_vector_bytes;
    }
}
dos_set_ds(dos_get_ss());
dos_ds_store16(vector_offset, 0);
