#pragma once

#include <stdint.h>
#include "FileAbstraction.hpp"
#include "IPbg3Parser.hpp"

class Pbg3Parser : public IPbg3Parser, public FileAbstraction
{
  public:
    Pbg3Parser();
    int32_t OpenArchive(const char *path);
    int32_t ReadBit();
    uint32_t ReadInt(uint32_t numBitsAsPowersOf2);
    int32_t ReadByteAssumeAligned();
    int32_t SeekToOffset(uint32_t fileOffset);
    int32_t SeekToNextByte();
    int32_t ReadByteAlignedData(uint8_t *data, uint32_t bytesToRead);

    void Close();
    int32_t ReadByte();

    ~Pbg3Parser();
};
