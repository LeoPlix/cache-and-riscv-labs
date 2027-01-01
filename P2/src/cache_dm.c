/* STUDENT FILE: Part 1 - Direct-mapped cache.
 * Implement only this mode here; cache.c supplies initialization/dispatch.
 * Keep helpers static and in this file. Do not call another student module.
 * Record CPU and lookup events through stats_record(). Memory transfers
 * record their own events automatically; never record those twice.
 */
#include "cache_impl.h"
#include "memory.h"
#include "stats.h"

uint8_t dm_read(Cache *cache, uint32_t address)
{
    uint32_t block_number = address / BLOCK_SIZE;
    uint32_t offset = address % BLOCK_SIZE;
    uint32_t line_index = block_number % L1_LINES;
    uint32_t tag = block_number / L1_LINES;

    stats_record(EVENT_CPU_READ);

    //there is a hit
    if (cache->l1[line_index].valid && cache->l1[line_index].tag == tag) {
        stats_record(EVENT_L1_HIT);

        return cache->l1[line_index].data[offset];
    } else { //there is a miss
        stats_record(EVENT_L1_MISS);

        //verification due to write-back and write-allocate (send what is currently in cache to the RAM)
        if (cache->l1[line_index].valid && cache->l1[line_index].dirty) {
            uint32_t old_address = (cache->l1[line_index].tag * L1_LINES + line_index) * BLOCK_SIZE;
            memory_write_block(old_address, cache->l1[line_index].data); //what is going to be sent to the principal memory
        }

        //fetch (goes to RAM to get the required block)
        uint32_t aligned_address = block_number * BLOCK_SIZE;
        memory_read_block(aligned_address, cache->l1[line_index].data);

        //update current address info
        cache->l1[line_index].valid = true;
        cache->l1[line_index].tag = tag;
        cache->l1[line_index].dirty = false;

        return cache->l1[line_index].data[offset];
    }
}

void dm_write(Cache *cache, uint32_t address, uint8_t value)
{
    uint32_t block_number = address / BLOCK_SIZE;
    uint32_t offset = address % BLOCK_SIZE;
    uint32_t line_index = block_number % L1_LINES;
    uint32_t tag = block_number / L1_LINES;

    stats_record(EVENT_CPU_WRITE);

    //there is a hit
    if (cache->l1[line_index].valid && cache->l1[line_index].tag == tag) {
        stats_record(EVENT_L1_HIT);

        cache->l1[line_index].data[offset] = value; //update the value
        cache->l1[line_index].dirty = true;        
    } else { // there is a miss
        stats_record(EVENT_L1_MISS);

        //verification due to write-back (send what is currently in cache to the RAM)
        if (cache->l1[line_index].valid && cache->l1[line_index].dirty) {
            uint32_t old_address = (cache->l1[line_index].tag * L1_LINES + line_index) * BLOCK_SIZE;
            memory_write_block(old_address, cache->l1[line_index].data);
        }

        //fetch (goes to RAM to get the required block due to write-allocate)
        uint32_t aligned_address = block_number * BLOCK_SIZE;
        memory_read_block(aligned_address, cache->l1[line_index].data);

        //update current address info
        cache->l1[line_index].valid = true;
        cache->l1[line_index].tag = tag;
        
        //update the byte and mark it dirty
        cache->l1[line_index].data[offset] = value;
        cache->l1[line_index].dirty = true;
    }
}

void dm_flush(Cache *cache)
{
    for (uint32_t i = 0; i < L1_LINES; i++) { //the dirty bit check ensures repeated flushes perform no transfers
        //write valid dirty blocks to memory, and clear their dirty bit
        if (cache->l1[i].valid && cache->l1[i].dirty) {
            uint32_t old_address = (cache->l1[i].tag * L1_LINES + i) * BLOCK_SIZE;
            memory_write_block(old_address, cache->l1[i].data);

            cache->l1[i].dirty = false;
        }
    }
}
