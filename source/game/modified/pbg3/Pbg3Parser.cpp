#include "pbg3/Pbg3Parser.hpp"

Pbg3Parser::Pbg3Parser() : IPbg3Parser(), FileAbstraction()
{
}

int32_t Pbg3Parser::OpenArchive(const char *path)
{
    this->Close();
    this->Reset();
    if (!FileAbstraction::Open(path, "r"))
    {
        return false;
    }
    this->fileSize = GetSize();
    return true;
}

void Pbg3Parser::Close()
{
    FileAbstraction::Close();
    this->Reset();
}

int32_t Pbg3Parser::ReadBit()
{
    if (!this->HasNonNullHandle())
    {
        return false;
    }

    if (this->bitIdxInCurByte == 0x80)
    {
        this->curByte = FileAbstraction::ReadByte();
        if (this->curByte == -1)
        {
            return false;
        }
        this->offsetInFile += 1;
        this->crc += this->curByte;
    }

    int32_t res = this->curByte & this->bitIdxInCurByte;
    this->bitIdxInCurByte >>= 1;
    if (this->bitIdxInCurByte == 0)
    {
        this->bitIdxInCurByte = 0x80;
    }
    return res != 0;
}

uint32_t Pbg3Parser::ReadInt(uint32_t numBitsAsPowersOf2)
{
    uint32_t remainingBits = 1 << (numBitsAsPowersOf2 - 1);
    uint32_t result = 0;

    if (!this->HasNonNullHandle())
    {
        return 0;
    }

    while (remainingBits != 0)
    {
        if (this->bitIdxInCurByte == 0x80)
        {
            this->curByte = FileAbstraction::ReadByte();
            if (this->curByte == -1)
            {
                return false;
            }
            this->offsetInFile += 1;
            this->crc += this->curByte;
        }
        uint32_t bitIdx = this->bitIdxInCurByte;
        if ((bitIdx & this->curByte) != 0)
        {
            result |= remainingBits;
        }
        remainingBits >>= 1;
        this->bitIdxInCurByte >>= 1;
        if (this->bitIdxInCurByte == 0)
        {
            this->bitIdxInCurByte = 0x80;
        }
    }

    return result;
}

int32_t Pbg3Parser::ReadByteAssumeAligned()
{
    if (this->offsetInFile < this->fileSize)
    {
        this->offsetInFile += 1;
    }

    return FileAbstraction::ReadByte();
}

int32_t Pbg3Parser::SeekToOffset(uint32_t fileOffset)
{
    if (fileOffset >= this->fileSize)
    {
        return false;
    }

    if (!this->SeekToNextByte())
    {
        return false;
    }

    if (!FileAbstraction::Seek(fileOffset, SEEK_SET))
    {
        return false;
    }

    this->offsetInFile = fileOffset;
    this->crc = 0;
    return true;
}

int32_t Pbg3Parser::SeekToNextByte()
{
    if (!this->HasNonNullHandle())
    {
        return false;
    }

    while (this->bitIdxInCurByte != 0x80)
    {
        this->ReadBit();
    }
    return true;
}

int32_t Pbg3Parser::ReadByteAlignedData(uint8_t *data, uint32_t bytesToRead)
{
    uint32_t numBytesRead;

    this->SeekToNextByte();
    return FileAbstraction::Read(data, bytesToRead, &numBytesRead);
}

int32_t Pbg3Parser::ReadByte()
{
    // MSVC generates an add -0x18 instruction to get the caller base here, while the original binary uses a sub 0x18?
    return Pbg3Parser::ReadByteAssumeAligned();
}

Pbg3Parser::~Pbg3Parser()
{
    this->Close();
}
