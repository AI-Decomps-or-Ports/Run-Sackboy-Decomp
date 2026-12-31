#include "SerialiseObject.h"

#include "Pak.h"

namespace Resource { Pak::File* OpenFile(const char* path); }

SerialiseObject* SerialiseObject::g_pList;

/** Reads the values from a text file. */
bool SerialiseObject::SerialiseIn(const char* newPath) {
    path = newPath;
    bool result = false;
    if (!path.empty()) {
        Pak::File* file = Resource::OpenFile(path.c_str());
        file->Seek(0, true);
        u32 size = file->Tell();
        file->Seek(0, false);
        char* text = new char[size];
        file->Read(text, size);
        file->Close();
        delete file;
        result = SerialiseIn(text, size);
        loaded = true;
        delete[] text;
    }
    return result;
}
