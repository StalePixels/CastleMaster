/* The ways into this bank. A far call takes no argument here. */
#include "game.h"

void *go_begin(void)
{
    rules_begin();
    return 0;
}

void *go_falling(void)
{
    rules_falling();
    return 0;
}

void *go_settle(void)
{
    rules_settle();
    return 0;
}

void *go_second(void)
{
    rules_second();
    return 0;
}

void *go_new(void)
{
    rules_new();
    return 0;
}

void *go_do(void)
{
    rules_command(command_now);
    return 0;
}

void *go_finish(void)
{
    rules_end(tick_now);
    return 0;
}

void *go_loaded(void)
{
    rules_resume();
    return 0;
}

void *go_power(void)
{
    return (void *)(uint16_t)rules_power();
}
