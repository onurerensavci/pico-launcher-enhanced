#include "common.h"
#include <nds/arm9/cache.h>
#include "OamManager.h"

void OamManager::Apply(vu16* dst)
{
    DC_FlushRange(&_oamTable, sizeof(gfx_oam_table_t));
    dma_ntrCopy32(3, &_oamTable, dst, sizeof(gfx_oam_table_t));
}

void OamManager::Clear()
{
    memset(&_oamTable, 0x2, sizeof(gfx_oam_table_t));
    _oamPtr = &_oamTable.objs[128];
    _mtxIdx = 0;
}
// Scratch for what doesn't fit, written and never read. Large enough for any single
// request, as no one view asks for a whole table.
static gfx_oam_table_t sOverflowTable;

gfx_oam_entry_t* OamManager::GetOverflowOams(u32 count)
{
    if (count > 128)
        count = 128;
    return &sOverflowTable.objs[128 - count];
}

gfx_oam_mtx_t* OamManager::GetOverflowMatrices(u32 count)
{
    return &sOverflowTable.mtxs[0];
}
