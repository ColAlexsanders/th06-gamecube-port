#pragma once

#include <stdint.h>
#include "Pbg3Parser.hpp"

struct Pbg3Entry
{
    uint32_t unk1;
    uint32_t unk2;
    uint32_t uncompressedSize;
    uint32_t dataOffset;
    uint32_t checksum;
    char filename[256];
};

class Pbg3Archive
{
  public:
    Pbg3Archive();
    ~Pbg3Archive();

    int32_t Release();

    int32_t Load(const char *path);
    int32_t ParseHeader();
    int32_t FindEntry(const char *path);
    uint32_t GetEntrySize(uint32_t entryIdx);
    uint8_t *ReadEntryRaw(uint32_t *outSize, uint32_t *outChecksum, int32_t entryIdx);
    uint8_t *ReadDecompressEntry(uint32_t entryIdx, const char *filename);

  private:
    Pbg3Parser *parser;
    void *unk;
    uint32_t numOfEntries;
    uint32_t fileTableOffset;
    Pbg3Entry *entries;
};

extern Pbg3Archive **g_Pbg3Archives;
