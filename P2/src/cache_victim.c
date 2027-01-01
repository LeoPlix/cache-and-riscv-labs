/* STUDENT FILE: Part 3 - Direct-mapped L1 plus victim cache.
 * Implement only this mode here; cache.c supplies initialization/dispatch.
 * Keep helpers static and in this file. Do not call another student module.
 * Record CPU and lookup events through stats_record(). Memory transfers
 * record their own events automatically; never record those twice.
 */
#include <string.h>
#include "cache_impl.h"
#include "memory.h"
#include "stats.h"

static void victim_handle_miss(Cache *cache, uint32_t block_number, uint32_t line_index, uint32_t tag)
{
    // check if block is in victim cache
    int hit_idx = -1;
    for (int i = 0; i < (int)VICTIM_BLOCKS; i++) {
        if (cache->victim[i].valid && cache->victim[i].block_number == block_number) {
            hit_idx = i;
            break;
        }
    }

    // victim hit
    if (hit_idx != -1) {
        stats_record(EVENT_VICTIM_HIT);

        if (cache->l1[line_index].valid) {
            // swap L1 block with victim block
            uint8_t temp_data[BLOCK_SIZE];
            memcpy(temp_data, cache->l1[line_index].data, BLOCK_SIZE);
            bool temp_dirty = cache->l1[line_index].dirty;
            uint32_t old_block = cache->l1[line_index].tag * L1_LINES + line_index;

            // move victim block to L1
            memcpy(cache->l1[line_index].data, cache->victim[hit_idx].data, BLOCK_SIZE);
            cache->l1[line_index].tag = tag;
            cache->l1[line_index].dirty = cache->victim[hit_idx].dirty;
            cache->l1[line_index].valid = true;

            // move old L1 block to victim
            memcpy(cache->victim[hit_idx].data, temp_data, BLOCK_SIZE);
            cache->victim[hit_idx].block_number = old_block;
            cache->victim[hit_idx].dirty = temp_dirty;
            cache->victim[hit_idx].valid = true;

            // update LRU timestamp
            cache->clock++;
            cache->victim[hit_idx].last_used = cache->clock;
        } else {
            // L1 was invalid, just move block to L1 and invalidate victim entry
            memcpy(cache->l1[line_index].data, cache->victim[hit_idx].data, BLOCK_SIZE);
            cache->l1[line_index].tag = tag;
            cache->l1[line_index].dirty = cache->victim[hit_idx].dirty;
            cache->l1[line_index].valid = true;

            cache->victim[hit_idx].valid = false;
        }
    } else { // victim miss
        stats_record(EVENT_VICTIM_MISS);

        if (cache->l1[line_index].valid) {
            // find lowest invalid entry, or LRU if all are valid
            int victim_slot = -1;
            for (int i = 0; i < (int)VICTIM_BLOCKS; i++) {
                if (!cache->victim[i].valid) {
                    victim_slot = i;
                    break;
                }
            }

            if (victim_slot == -1) {
                // all valid, find LRU (smallest last_used)
                victim_slot = 0;
                for (int i = 1; i < (int)VICTIM_BLOCKS; i++) {
                    if (cache->victim[i].last_used < cache->victim[victim_slot].last_used) {
                        victim_slot = i;
                    }
                }
            }

            // if evicted victim block is dirty, write back to RAM
            if (cache->victim[victim_slot].valid && cache->victim[victim_slot].dirty) {
                uint32_t old_address = cache->victim[victim_slot].block_number * BLOCK_SIZE;
                memory_write_block(old_address, cache->victim[victim_slot].data);
            }

            // move old L1 block to victim cache
            uint32_t old_block = cache->l1[line_index].tag * L1_LINES + line_index;
            memcpy(cache->victim[victim_slot].data, cache->l1[line_index].data, BLOCK_SIZE);
            cache->victim[victim_slot].block_number = old_block;
            cache->victim[victim_slot].dirty = cache->l1[line_index].dirty;
            cache->victim[victim_slot].valid = true;

            // update LRU timestamp
            cache->clock++;
            cache->victim[victim_slot].last_used = cache->clock;
        }

        // fetch new block from RAM into L1
        uint32_t aligned_address = block_number * BLOCK_SIZE;
        memory_read_block(aligned_address, cache->l1[line_index].data);
        cache->l1[line_index].valid = true;
        cache->l1[line_index].tag = tag;
        cache->l1[line_index].dirty = false;
    }
}

uint8_t victim_read(Cache *cache, uint32_t address)
{
    uint32_t block_number = address / BLOCK_SIZE;
    uint32_t offset = address % BLOCK_SIZE;
    uint32_t line_index = block_number % L1_LINES;
    uint32_t tag = block_number / L1_LINES;

    stats_record(EVENT_CPU_READ);

    // check L1 hit
    if (cache->l1[line_index].valid && cache->l1[line_index].tag == tag) {
        stats_record(EVENT_L1_HIT);
        return cache->l1[line_index].data[offset];
    }

    // L1 miss
    stats_record(EVENT_L1_MISS);
    victim_handle_miss(cache, block_number, line_index, tag);

    return cache->l1[line_index].data[offset];
}

void victim_write(Cache *cache, uint32_t address, uint8_t value)
{
    uint32_t block_number = address / BLOCK_SIZE;
    uint32_t offset = address % BLOCK_SIZE;
    uint32_t line_index = block_number % L1_LINES;
    uint32_t tag = block_number / L1_LINES;

    stats_record(EVENT_CPU_WRITE);

    // check L1 hit
    if (cache->l1[line_index].valid && cache->l1[line_index].tag == tag) {
        stats_record(EVENT_L1_HIT);
        cache->l1[line_index].data[offset] = value;
        cache->l1[line_index].dirty = true;
        return;
    }

    // L1 miss (write-allocate)
    stats_record(EVENT_L1_MISS);
    victim_handle_miss(cache, block_number, line_index, tag);

    cache->l1[line_index].data[offset] = value;
    cache->l1[line_index].dirty = true;
}

void victim_flush(Cache *cache)
{
    // flush L1 first
    for (uint32_t i = 0; i < L1_LINES; i++) {
        if (cache->l1[i].valid && cache->l1[i].dirty) {
            uint32_t old_address = (cache->l1[i].tag * L1_LINES + i) * BLOCK_SIZE;
            memory_write_block(old_address, cache->l1[i].data);
            cache->l1[i].dirty = false;
        }
    }

    // flush victim cache
    for (uint32_t i = 0; i < VICTIM_BLOCKS; i++) {
        if (cache->victim[i].valid && cache->victim[i].dirty) {
            uint32_t old_address = cache->victim[i].block_number * BLOCK_SIZE;
            memory_write_block(old_address, cache->victim[i].data);
            cache->victim[i].dirty = false;
        }
    }
}
