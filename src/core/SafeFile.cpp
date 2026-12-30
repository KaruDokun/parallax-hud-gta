#include "core/SafeFile.h"

#include <fstream>
#include <ios>
#include <system_error>

namespace parallax
{
    namespace
    {
        bool Write(const std::filesystem::path& path, std::string_view text)
        {
            std::ofstream file(path, std::ios::binary | std::ios::trunc);
            file.write(text.data(), static_cast<std::streamsize>(text.size()));
            file.close();
            return !file.fail();
        }
    }

    bool SaveFile(const std::filesystem::path& path, std::string_view text)
    {
        std::filesystem::path unfinished = path;
        unfinished += ".new";
        std::error_code error;
        if (Write(unfinished, text))
        {
            std::filesystem::rename(unfinished, path, error);
            if (!error)
            {
                return true;
            }
        }
        std::filesystem::remove(unfinished, error);
        // Another program may hold the file open in a way that it can be written but not replaced.
        return Write(path, text);
    }
}
