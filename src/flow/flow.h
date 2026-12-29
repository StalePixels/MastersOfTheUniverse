#ifndef FLOW_H
#define FLOW_H

/* Bank flow: sp_far16(flow_run, SP_BANK16(BANK_FLOW)) after boot_run. It does not return. */
void *flow_run(void);

#endif
