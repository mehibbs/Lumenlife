#pragma once

namespace LumeWorlds
{
    // A release owns its save slots even when the on-disk format is unchanged.
    // The clock and Field Guide must resolve the same manual save.
    inline constexpr unsigned FolderVersion = 144;
}
