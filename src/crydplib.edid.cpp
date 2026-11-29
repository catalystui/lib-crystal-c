#include "crydplib.h"

/* -------------------------------------------------------------------------------------------------
 * C API :: EDID OPERATIONS
 * ------------------------------------------------------------------------------------------------- */

void crydp_edid_get_descriptor(CATMMLIB_POINTER edid, CATALYST_ASCIIW output) {
    const CATALYST_BYTE* bytes = (const CATALYST_BYTE*) edid;
    output[0] = 0;
    for (CATALYST_BYTE offset = 0x36; offset <= 0x6C; offset += 18) {
        const CATALYST_BYTE* block = bytes + offset;
        if (block[0] || block[1] || block[2]) continue;
        /* Standard name tag, plus the alternate placement accepted by NetCoreOLD. */
        if (!((block[3] == 0xFC && block[4] == 0) ||
            (block[3] == 0 && block[4] == 0xFC))) continue;

        const CATALYST_BYTE* name = block + 5;
        CATALYST_BYTE end = 0;
        while (end < 13 && name[end] != 0x0A && name[end] != 0) {
            if (name[end] < 0x20 || name[end] > 0x7E) break;
            ++end;
        }
        if (end < 13 && name[end] != 0x0A && name[end] != 0) continue;
        CATALYST_BYTE begin = 0;
        while (begin < end && name[begin] == 0x20) ++begin;
        while (end > begin && name[end - 1] == 0x20) --end;
        if (begin == end) continue;

        CATALYST_BYTE length = (CATALYST_BYTE) (end - begin);
        catmm_copy(output, name + begin, length);
        output[length] = 0;
        return;
    }
}

void crydp_edid_get_manufacturer(CATMMLIB_POINTER edid, CATALYST_ASCIIW output) {
    const CATALYST_BYTE* bytes = (const CATALYST_BYTE*) edid;
    /* Three five-bit letters span two bytes, without a wider scalar. */
    CATALYST_BYTE first = (CATALYST_BYTE) ((bytes[8] >> 2) & 0x1F);
    CATALYST_BYTE second = (CATALYST_BYTE) (((bytes[8] & 0x03) << 3) | (bytes[9] >> 5));
    CATALYST_BYTE third = (CATALYST_BYTE) (bytes[9] & 0x1F);
    output[0] = 0;
    if (!first || first > 26 || !second || second > 26 || !third || third > 26) return;
    output[0] = (CATALYST_ASCII_CODE_UNIT) (0x40 + first);
    output[1] = (CATALYST_ASCII_CODE_UNIT) (0x40 + second);
    output[2] = (CATALYST_ASCII_CODE_UNIT) (0x40 + third);
    output[3] = 0;
}
