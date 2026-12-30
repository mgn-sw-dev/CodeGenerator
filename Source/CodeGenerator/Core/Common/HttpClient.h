#pragma once

#include <string>

namespace CodeGenerator::Core::Common
{
    /** Loads files from the web. Uses WinHTTP, which is part of Windows, with its certificates
     *  and proxy settings. */
    class HttpClient
    {
    public:
        /** Loads the content of @p url (http or https), redirects are followed.
         *  @throw runtime_error if the content cannot be loaded or on other systems than Windows. */
        static std::string get(const std::string & url);
    };

}
