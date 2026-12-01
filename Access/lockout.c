#include "lockout.h"
#include "veh_config.h"

uint8_t  reject_count     = 0;
bool     is_locked_out    = false;
uint32_t lockout_start_ms = 0;

static void lockout_clear(void)
{
    is_locked_out = false;
    reject_count  = 0;
}

void lockout_init(void)
{
    lockout_clear();
}

bool lockout_on_reject(uint32_t now_ms)
{
    if (is_locked_out) {
        return false;
    }
    reject_count++;
    if (reject_count >= MAX_CONSECUTIVE_REJECTS) {
        is_locked_out    = true;
        lockout_start_ms = now_ms;
        return true;
    }
    return false;
}

void lockout_on_success(void)
{
    reject_count = 0;
}

void lockout_update(uint32_t now_ms)
{
    if (is_locked_out && (now_ms - lockout_start_ms) >= LOCKOUT_MS) {
        lockout_clear();
    }
}
