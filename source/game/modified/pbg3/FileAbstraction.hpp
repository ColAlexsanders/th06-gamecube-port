#pragma once

#include <stdint.h>
#include <cstdio>

enum AccessMode
{
    ACCESS_READ,
    ACCESS_WRITE,
    ACCESS_INVALID
};

class IFileAbstraction
{
  public:
    virtual int32_t Open(const char *filename, const char *mode) = 0;
    virtual void Close() = 0;
    virtual int32_t Read(uint8_t *data, uint32_t dataLen, uint32_t *numBytesRead) = 0;
    virtual int32_t Write(const uint8_t *data, uint32_t dataLen, uint32_t *outWritten) = 0;
    virtual int32_t ReadByte() = 0;
    virtual int32_t WriteByte(uint32_t b) = 0;
    virtual int32_t Seek(uint32_t amount, uint32_t seekFrom) = 0;
    virtual uint32_t Tell() = 0;
    virtual uint32_t GetSize() = 0;
    virtual uint8_t *ReadWholeFile(uint32_t maxSize) = 0;
};

class FileAbstraction : public IFileAbstraction
{
  public:
    FileAbstraction();
    ~FileAbstraction();

    virtual int32_t Open(const char *filename, const char *mode);
    virtual void Close();
    virtual int32_t Read(uint8_t *data, uint32_t dataLen, uint32_t *numBytesRead);
    virtual int32_t Write(const uint8_t *data, uint32_t dataLen, uint32_t *outWritten);
    virtual int32_t ReadByte();
    virtual int32_t WriteByte(uint32_t b);
    virtual int32_t Seek(uint32_t amount, uint32_t seekFrom);
    virtual uint32_t Tell();
    virtual uint32_t GetSize();
    virtual uint8_t *ReadWholeFile(uint32_t maxSize);

    bool HasNonNullHandle()
    {
        return this->handle != NULL;
    }

  protected:
    std::FILE *handle;

  private:
    AccessMode access;
};
