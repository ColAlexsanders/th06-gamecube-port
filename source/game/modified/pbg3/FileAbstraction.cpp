#include "pbg3/FileAbstraction.hpp"
#include "FileSystem.hpp"

FileAbstraction::FileAbstraction()
{
    handle = NULL;
    access = ACCESS_INVALID;
}

int32_t FileAbstraction::Open(const char *filename, const char *mode)
{
    char openMode[] = "*b";

    this->Close();

    const char *curMode;
    for (curMode = mode; *curMode != '\0'; curMode += 1)
    {
        if (*curMode == 'r')
        {
            this->access = ACCESS_READ;
            openMode[0] = 'r';
            break;
        }
        else if (*curMode == 'w')
        {
            this->access = ACCESS_WRITE;
            openMode[0] = 'w';
            break;
        }
        else if (*curMode == 'a')
        {
            this->access = ACCESS_WRITE;
            openMode[0] = 'a';
            break;
        }
    }

    if (*curMode == '\0')
    {
        return 0;
    }

    this->handle = FileSystem::FopenUTF8(filename, openMode);

    if (this->handle == NULL)
        return 0;

    return 1;
}

void FileAbstraction::Close()
{
    if (this->handle != NULL)
    {
        std::fclose(this->handle);
        this->handle = NULL;
        this->access = ACCESS_INVALID;
    }
}

int32_t FileAbstraction::Read(uint8_t *data, uint32_t dataLen, uint32_t *numBytesRead)
{
    if (this->access != ACCESS_READ)
    {
        return false;
    }

    *numBytesRead = std::fread(data, 1, dataLen, this->handle);

    return !(dataLen != 0 && *numBytesRead < dataLen);
}

int32_t FileAbstraction::Write(const uint8_t *data, uint32_t dataLen, uint32_t *outWritten)
{
    if (this->access != ACCESS_WRITE)
    {
        return false;
    }

    *outWritten = std::fwrite(data, 1, dataLen, this->handle);

    return !(dataLen != 0 && *outWritten < dataLen);
}

int32_t FileAbstraction::ReadByte()
{
    uint8_t data;
    uint32_t outBytesRead;

    if (!this->Read(&data, 1, &outBytesRead))
    {
        return -1;
    }
    else
    {
        if (outBytesRead == 0)
        {
            return -1;
        }
        return data;
    }
}

int32_t FileAbstraction::WriteByte(uint32_t b)
{
    uint8_t outByte;
    uint32_t outBytesWritten;

    outByte = b;
    if (!this->Write(&outByte, 1, &outBytesWritten))
    {
        return -1;
    }
    else
    {
        if (outBytesWritten == 0)
        {
            return -1;
        }
        return b;
    }
}

int32_t FileAbstraction::Seek(uint32_t amount, uint32_t seekFrom)
{
    if (this->handle == NULL)
    {
        return 0;
    }

    std::fseek(this->handle, amount, seekFrom);
    return 1;
}

uint32_t FileAbstraction::Tell()
{
    if (this->handle == NULL)
    {
        return 0;
    }

    return std::ftell(this->handle);
}

uint32_t FileAbstraction::GetSize()
{
    if (this->handle == NULL)
    {
        return 0;
    }

    long curPos = std::ftell(this->handle);
    std::fseek(this->handle, 0, SEEK_END);
    uint32_t fileLen = (uint32_t)std::ftell(this->handle);
    std::fseek(this->handle, curPos, SEEK_SET);

    return fileLen;
}

uint8_t *FileAbstraction::ReadWholeFile(uint32_t maxSize)
{
    if (this->access != ACCESS_READ)
    {
        return NULL;
    }

    uint32_t dataLen = this->GetSize();
    uint32_t outDataLen;
    if (dataLen <= maxSize)
    {
        uint8_t *data = new uint8_t[dataLen];
        if (data != NULL)
        {
            uint32_t oldLocation = this->Tell();
            // Pretty sure the plan here was to seek to 0, but woops the code
            // is buggy.
            if (this->Seek(oldLocation, SEEK_SET) != 0)
            {
                if (this->Read(data, dataLen, &outDataLen) == 0)
                {
                    delete[] data;
                    return NULL;
                }
                this->Seek(oldLocation, SEEK_SET);
                return data;
            }
            // Yes, this case leaks the data. Amazing, I know.
        }
    }
    return NULL;
}

FileAbstraction::~FileAbstraction()
{
    this->Close();
}
