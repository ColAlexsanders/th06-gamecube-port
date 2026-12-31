#include <cstddef>
#include <cstdlib>
#include <cstring>

#include "pbg3/Pbg3Archive.hpp"

Pbg3Archive **g_Pbg3Archives;

Pbg3Archive::Pbg3Archive()
{
    this->fileTableOffset = 0;
    this->numOfEntries = 0;
    this->entries = NULL;
    this->parser = NULL;
    this->unk = NULL;
}

int32_t Pbg3Archive::ParseHeader()
{
    if (this->parser->ReadMagic() != 0x33474250)
    {
        if (this->parser != NULL)
        {
            delete this->parser;
            this->parser = NULL;
        }
        return false;
    }

    this->numOfEntries = this->parser->ReadVarInt();
    this->fileTableOffset = this->parser->ReadVarInt();
    if (!this->parser->SeekToOffset(this->fileTableOffset))
    {
        if (this->parser != NULL)
        {
            delete this->parser;
            this->parser = NULL;
        }
        return false;
    }

    this->entries = new Pbg3Entry[this->numOfEntries];
    if (this->entries == NULL)
    {
        if (this->parser != NULL)
        {
            delete this->parser;
            this->parser = NULL;
        }
        return false;
    }

    for (uint32_t idx = 0; idx < this->numOfEntries; idx += 1)
    {
        this->entries[idx].unk2 = this->parser->ReadVarInt();
        this->entries[idx].unk1 = this->parser->ReadVarInt();
        this->entries[idx].checksum = this->parser->ReadVarInt();
        this->entries[idx].dataOffset = this->parser->ReadVarInt();
        this->entries[idx].uncompressedSize = this->parser->ReadVarInt();
        if (!this->parser->ReadString(this->entries[idx].filename, sizeof(this->entries[idx].filename)))
        {
            if (this->parser != NULL)
            {
                delete this->parser;
                this->parser = NULL;
            }
            if (this->entries != NULL)
            {
                delete[] this->entries;
                this->entries = NULL;
            }

            return false;
        }
    }

    return true;
}

int32_t Pbg3Archive::Release()
{
    this->fileTableOffset = 0;
    this->numOfEntries = 0;
    if (this->parser != NULL)
    {
        delete this->parser;
        this->parser = NULL;
    }
    if (this->entries != NULL)
    {
        delete[] this->entries;
        this->entries = NULL;
    }
    std::free(this->unk);
    return true;
}

int32_t Pbg3Archive::FindEntry(const char *path)
{
    for (uint32_t entryIdx = 0; entryIdx < this->numOfEntries; entryIdx += 1)
    {
        char *entryFilename = this->entries[entryIdx].filename;
        int32_t res = std::strcmp(path, entryFilename);
        if (res == 0)
        {
            return entryIdx;
        }
    }
    return -1;
}

uint32_t Pbg3Archive::GetEntrySize(uint32_t entryIdx)
{
    if (entryIdx >= this->numOfEntries)
    {
        return 0;
    }

    return this->entries[entryIdx].uncompressedSize;
}

uint8_t *Pbg3Archive::ReadEntryRaw(uint32_t *outSize, uint32_t *outChecksum, int32_t entryIdx)
{
    if (this->parser == NULL)
    {
        return NULL;
    }

    if (entryIdx >= this->numOfEntries)
        return NULL;

    if (outSize == NULL)
        return NULL;

    if (outChecksum == NULL)
        return NULL;

    if (!this->parser->SeekToOffset(this->entries[entryIdx].dataOffset))
        return NULL;

    uint32_t size;
    if (entryIdx == this->numOfEntries - 1)
    {
        size = this->fileTableOffset - this->entries[entryIdx].dataOffset;
    }
    else
    {
        size = this->entries[entryIdx + 1].dataOffset - this->entries[entryIdx].dataOffset;
    }

    uint8_t *data = (uint8_t *)malloc(size);
    if (data == NULL)
        return NULL;

    if (!this->parser->ReadByteAlignedData(data, size))
    {
        free(data);
        return NULL;
    }

    *outChecksum = this->entries[entryIdx].checksum;
    *outSize = size;
    return data;
}

Pbg3Archive::~Pbg3Archive()
{
    this->Release();
}

int32_t Pbg3Archive::Load(const char *path)
{
    if (!this->Release())
    {
        return false;
    }

    this->parser = new Pbg3Parser();
    if (this->parser == NULL)
    {
        return false;
    }

    if (!this->parser->OpenArchive(path))
    {
        if (this->parser != NULL)
        {
            delete this->parser;
            this->parser = NULL;
        }
        return false;
    }

    return this->ParseHeader();
}

#define LZSS_DICTSIZE 0x2000
#define LZSS_DICTSIZE_MASK 0x1fff
#define LZSS_MIN_MATCH 3

#define DEC_NEXT_BIT()                                                                                                 \
    inBitMask >>= 1;                                                                                                   \
    if (inBitMask == 0)                                                                                                \
    {                                                                                                                  \
        inBitMask = 0x80;                                                                                              \
    }

#define DEC_WRITE_BYTE(data)                                                                                           \
    *outCursor++ = data;                                                                                               \
    dict[dictHead] = data;                                                                                             \
    dictHead = (dictHead + 1) & LZSS_DICTSIZE_MASK;

#define DEC_HANDLE_FETCH_NEW_BYTE()                                                                                    \
    if (inBitMask == 0x80)                                                                                             \
    {                                                                                                                  \
        currByte = *inCursor;                                                                                          \
        if (inCursor - rawData >= (int32_t)size)                                                                           \
        {                                                                                                              \
            currByte = 0;                                                                                              \
        }                                                                                                              \
        else                                                                                                           \
        {                                                                                                              \
            inCursor++;                                                                                                \
        }                                                                                                              \
        checksum += currByte;                                                                                          \
    }

#define DEC_READ_FLAG_BIT()                                                                                            \
    DEC_HANDLE_FETCH_NEW_BYTE();                                                                                       \
    opcode = currByte & inBitMask;                                                                                     \
    DEC_NEXT_BIT();

#define DEC_READ_BITS(bitsCount)                                                                                       \
    outBitMask = 0x01 << (bitsCount - 1);                                                                              \
    inBits = 0;                                                                                                        \
    while (outBitMask != 0)                                                                                            \
    {                                                                                                                  \
        DEC_HANDLE_FETCH_NEW_BYTE();                                                                                   \
        if ((currByte & inBitMask) != 0)                                                                               \
        {                                                                                                              \
            inBits |= outBitMask;                                                                                      \
        }                                                                                                              \
        outBitMask >>= 1;                                                                                              \
        DEC_NEXT_BIT();                                                                                                \
    }

uint8_t *Pbg3Archive::ReadDecompressEntry(uint32_t entryIdx, const char *filename)
{
    if (entryIdx >= this->numOfEntries || this->parser == NULL)
        return NULL;

    uint32_t size = this->GetEntrySize(entryIdx);
    uint8_t *out = (uint8_t *)malloc(size);
    if (out == NULL)
        return NULL;

    uint8_t *outCursor = out;

    uint32_t expectedCsum;
    uint8_t *rawData = this->ReadEntryRaw(&size, &expectedCsum, entryIdx);

    if (rawData == NULL)
    {
        if (out != NULL)
        {
            free(out);
            out = NULL;
        }
        return NULL;
    }

    uint8_t *inCursor = rawData;
    uint8_t inBitMask = 0x80;
    uint32_t checksum = 0;
    uint32_t dictHead = 1;

    uint8_t dict[LZSS_DICTSIZE];

    // Memset doesn't produce matching assembly
    for (int32_t i = 0; i < LZSS_DICTSIZE; i++)
    {
        dict[i] = 0;
    }

    uint32_t currByte;
    uint32_t inBits;
    uint32_t outBitMask;
    uint32_t matchOffset;
    uint32_t opcode;

    for (;;)
    {
        DEC_READ_FLAG_BIT();

        // Read literal byte from next 8 bits
        if (opcode != 0)
        {
            DEC_READ_BITS(8);
            DEC_WRITE_BYTE(inBits);
        }
        // Copy from dictionary, 13 bit offset, then 4 bit length
        else
        {
            DEC_READ_BITS(13);

            matchOffset = inBits;
            if (matchOffset == 0)
            {
                break;
            }

            DEC_READ_BITS(4);

            for (int32_t i = 0; i <= (int32_t)inBits + 2; i++)
            {
                uint32_t c = dict[(matchOffset + i) & LZSS_DICTSIZE_MASK];
                DEC_WRITE_BYTE(c);
            }
        }
    }

    // Skip past any remaining bits in the data
    while (inBitMask != 0x80)
    {
        DEC_READ_FLAG_BIT();
    }

    free(rawData);

    if (this->entries[entryIdx].checksum != checksum)
    {
        if (out != NULL)
        {
            free(out);
            out = NULL;
        }
        return NULL;
    }

    return out;
}
