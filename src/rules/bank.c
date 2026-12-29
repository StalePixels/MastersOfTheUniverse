/* The way into bank rules. */
#include "rules/rules.h"

void *rules_run(void)
{
    rules_forever();
    return 0;
}
