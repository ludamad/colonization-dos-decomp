// @casm environment-scan=program-name df=clear scan-domain=terminated-nonvolatile
dos_set_es(dos_ds_load16(0x27B2));
dos_set_es(dos_es_load16(0x002C));
dos_ds_store16(0x27D7, dos_get_es());
word_value = 0;
byte_count = 0;
slash_count = (uint16_t)-32768;
argc_or_vector_bytes = 0;
uint8_t ch;
do {
    while (slash_count != 0) {
        ch = dos_es_load8(argc_or_vector_bytes);
        ++argc_or_vector_bytes;
        --slash_count;
        if (ch == 0) break;
    }
    ch = dos_es_load8(argc_or_vector_bytes);
    ++argc_or_vector_bytes;
} while (ch != 0);
argc_or_vector_bytes += 2;
dos_ds_store16(0x27D5, argc_or_vector_bytes);
slash_count = (uint16_t)-1;
while (slash_count != 0) {
    ch = dos_es_load8(argc_or_vector_bytes);
    ++argc_or_vector_bytes;
    --slash_count;
    if (ch == 0) break;
}
slash_count ^= (uint16_t)-1;
byte_count = slash_count;
