#pragma once
#include <libtwl/gfx/gfxOam.h>
#include <libtwl/dma/dmaNitro.h>
#include <string.h>

/// @brief Class for managing oams and affine matrices.
class alignas(32) OamManager
{
  public:
    OamManager()
    {
        Clear();
    }

    /// @brief Hands out count oams from the end of the table. A frame that wants more
    ///        than the 128 there are gets the rest in a scratch table that is never shown:
    ///        those sprites are dropped for the frame. Going on below the table would
    ///        write over whatever lies before it in memory, which with a theme's music
    ///        playing took the arm7 down.
    gfx_oam_entry_t* AllocOams(u32 count)
    {
        if (count > (u32)(_oamPtr - _oamTable.objs))
            return GetOverflowOams(count);
        _oamPtr -= count;
        return _oamPtr;
    }

    /// @brief Matrices past the 32 there are share the last one.
    gfx_oam_mtx_t* AllocMatrices(u32 count, u32& mtxId)
    {
        if (_mtxIdx + count > 32)
        {
            mtxId = 31;
            return GetOverflowMatrices(count);
        }
        mtxId = _mtxIdx;
        gfx_oam_mtx_t* result = &_oamTable.mtxs[_mtxIdx];
        _mtxIdx += count;
        return result;
    }

    void Apply(vu16* dst);

    void Clear();

private:
    static gfx_oam_entry_t* GetOverflowOams(u32 count);
    static gfx_oam_mtx_t* GetOverflowMatrices(u32 count);

    gfx_oam_table_t _oamTable alignas(32);
    gfx_oam_entry_t* _oamPtr;
    u32 _mtxIdx;
};
