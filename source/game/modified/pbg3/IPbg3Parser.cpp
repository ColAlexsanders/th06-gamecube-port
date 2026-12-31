#include "pbg3/IPbg3Parser.hpp"
#include <cstddef>

void IPbg3Parser::Reset()
{
    this->bitIdxInCurByte = 128;
    this->offsetInFile = 0;
    this->fileSize = 0;
    this->curByte = 0;
    this->crc = 0;
}

uint32_t IPbg3Parser::ReadVarInt()
{
    uint32_t res = 0;
    int32_t varintHdr = 0;

    if (this->ReadBit())
    {
        varintHdr = 2;
    }
    if (this->ReadBit())
    {
        varintHdr |= 1;
    }

    uint32_t intLen;
    switch (varintHdr)
    {
    case 0:
        intLen = 0x80;
        break;
    case 1:
        intLen = 0x8000;
        break;
    case 2:
        intLen = 0x800000;
        break;
    case 3:
        intLen = 0x80000000;
        break;
    default:
        // TODO: There's probably a way to match without goto, but
        // I can't figure it out... a simple `return 0;` won't share
        // the function epilogue with the other return res.
        goto end;
    }

    do
    {
        if (this->ReadBit())
        {
            res |= intLen;
        }
        intLen >>= 1;
    } while (intLen != 0);
end:
    return res;
}

uint32_t IPbg3Parser::ReadMagic()
{
    uint32_t b0 = this->ReadInt(8);
    uint32_t b1 = b0 + (this->ReadInt(8) << 8);
    uint32_t b2 = b1 + (this->ReadInt(8) << 16);
    uint32_t b3 = b2 + (this->ReadInt(8) << 24);

    return b3;
}

uint32_t IPbg3Parser::ReadString(char *out, uint32_t maxSize)
{
    if (out == NULL)
        return false;

    for (uint32_t idx = 0; idx < maxSize; idx++)
    {
        out[idx] = this->ReadInt(8);
        if (out[idx] == '\0')
        {
            return true;
        }
    }

    return false;
}
