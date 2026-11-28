uint16_t token = dos_irq_save_disable();
callback_offset = offset;
// @casm store=moffs
callback_segment = segment;
segment |= offset;
running = 0;
reentrant = 0;
pending = 0;
// @casm store=moffs
callback_enabled = segment;
dos_irq_restore(token);
