/* STUDENT FILE: Part 2 - Two-way set-associative cache.
 * Implement only this mode here; cache.c supplies initialization/dispatch.
 * Keep helpers static and in this file. Do not call another student module.
 * Record CPU and lookup events through stats_record(). Memory transfers
 * record their own events automatically; never record those twice.
 */
#include <stddef.h>
#include "cache_impl.h"
#include "memory.h"
#include "stats.h"

#define SA2_WAYS 2
#define SA2_SETS (L1_LINES / SA2_WAYS)

/* Performs the L1 lookup (one lookup event), handling the miss if needed
 * (dirty write-back, then fetch), and returns the line holding the block.
 * The line is made most recently used. */
static L1Line *sa2_access(Cache *cache, uint32_t address)
{
    uint32_t block_number = address / BLOCK_SIZE;
    uint32_t set = block_number % SA2_SETS;
    uint32_t tag = block_number / SA2_SETS;
    L1Line *ways = &cache->l1[SA2_WAYS * set];
    L1Line *line = NULL;

    /* search both ways of the indexed set (a single lookup) */
    for (int w = 0; w < SA2_WAYS; w++) {
        if (ways[w].valid && ways[w].tag == tag) {
            line = &ways[w];
            break;
        }
    }

    if (line != NULL) {
        stats_record(EVENT_L1_HIT);
    } else {
        stats_record(EVENT_L1_MISS);

        /* choose the lowest-numbered invalid way, otherwise the LRU way */
        if (!ways[0].valid) {
            line = &ways[0];
        } else if (!ways[1].valid) {
            line = &ways[1];
        } else {
            line = (ways[0].last_used <= ways[1].last_used) ? &ways[0] : &ways[1];
        }

        /* write-back of the old block before replacing it */
        if (line->valid && line->dirty) {
            uint32_t old_block = line->tag * SA2_SETS + set;
            memory_write_block(old_block * BLOCK_SIZE, line->data);
        }

        /* fetch the whole aligned block (clean until written) */
        memory_read_block(block_number * BLOCK_SIZE, line->data);
        line->valid = true;
        line->dirty = false;
        line->tag = tag;
    }

    /* every completed access makes the way most recently used */
    line->last_used = ++cache->clock;
    return line;
}

uint8_t sa2_read(Cache *cache, uint32_t address)
{
    stats_record(EVENT_CPU_READ);
    L1Line *line = sa2_access(cache, address);
    return line->data[address % BLOCK_SIZE];
}

void sa2_write(Cache *cache, uint32_t address, uint8_t value)
{
    stats_record(EVENT_CPU_WRITE);
    L1Line *line = sa2_access(cache, address);
    line->data[address % BLOCK_SIZE] = value;
    line->dirty = true;
}

void sa2_flush(Cache *cache)
{
    /* increasing set order, then way order = increasing array index */
    for (uint32_t s = 0; s < SA2_SETS; s++) {
        for (uint32_t w = 0; w < SA2_WAYS; w++) {
            L1Line *line = &cache->l1[SA2_WAYS * s + w];
            if (line->valid && line->dirty) {
                uint32_t block = line->tag * SA2_SETS + s;
                memory_write_block(block * BLOCK_SIZE, line->data);
                line->dirty = false;
            }
        }
    }
}