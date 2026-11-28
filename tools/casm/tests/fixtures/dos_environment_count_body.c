// @casm environment-scan=entries df=clear scan-domain=terminated-nonvolatile
dos_set_es(dos_ds_load16(0x27B2));
vector_cursor = dos_es_load16(0x002C);
dos_set_es(vector_cursor);
word_value = 0;
entries_or_bytes = 0;
extent_or_slots = 0;
remaining = (uint16_t)-1;
if (vector_cursor != 0 && dos_es_load8(0) != 0) {
    uint8_t ch;
    do {
        while (remaining != 0) {
            ch = dos_es_load8(extent_or_slots);
            ++extent_or_slots;
            --remaining;
            if (ch == 0) break;
        }
        ++entries_or_bytes;
        ch = dos_es_load8(extent_or_slots);
        ++extent_or_slots;
    } while (ch != 0);
}
word_value = extent_or_slots;
++word_value;
word_value &= (uint16_t)-2;
++entries_or_bytes;
extent_or_slots = entries_or_bytes;
entries_or_bytes <<= 1;
