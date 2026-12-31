#pragma once

#include <stdint.h>

class IPbg3Parser
{
  public:
    IPbg3Parser()
    {
        this->Reset();
    }
    void Reset();
    uint32_t ReadVarInt();
    uint32_t ReadMagic();
    uint32_t ReadString(char *out, uint32_t maxSize);
    virtual int32_t ReadBit() = 0;
    virtual uint32_t ReadInt(uint32_t numBitsAsPowersOf2) = 0;
    virtual int32_t ReadByteAssumeAligned() = 0;
    virtual int32_t SeekToOffset(uint32_t fileOffset) = 0;
    virtual int32_t SeekToNextByte() = 0;
    virtual int32_t ReadByteAlignedData(uint8_t *data, uint32_t bytesToRead) = 0;
    virtual ~IPbg3Parser()
    {
    }

  protected:
    uint32_t offsetInFile;
    uint32_t fileSize;
    uint32_t curByte;
    uint8_t bitIdxInCurByte;
    uint32_t crc;
};
